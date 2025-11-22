from dash import Dash, html, dcc
from dash.dependencies import Input, Output
import plotly.graph_objects as go
import pandas as pd
import paho.mqtt.client as mqtt
import threading
import dash

# KONFIGURASI MQTT
BROKER = "broker.hivemq.com"
TOPIC_POT = "your-mqtt-topic"
TOPIC_LDR = "your-mqtt-topic"
TOPIC_LED = "your-mqtt-topic"

# Data awal
data = pd.DataFrame(columns=["time", "pot_value", "ldr_value"])
latest_led_state = "OFF"
latest_pot_value = 0
latest_ldr_value = 0

# MQTT CALLBACK
def on_message(client, userdata, msg):
    global data, latest_pot_value, latest_ldr_value
    try:
        topic = msg.topic
        payload = msg.payload.decode()
        value = float(payload)
        now = pd.Timestamp.now()

        if topic == TOPIC_POT:
            latest_pot_value = value
        elif topic == TOPIC_LDR:
            latest_ldr_value = value

        # Hanya tambahkan ke DataFrame jika dua sensor sudah punya data
        new_data = pd.DataFrame({
            "time": [now],
            "pot_value": [latest_pot_value],
            "ldr_value": [latest_ldr_value]
        })
        data = pd.concat([data, new_data]).tail(100)
    except:
        pass


# MQTT THREAD
def mqtt_thread():
    client = mqtt.Client()
    client.on_message = on_message
    client.connect(BROKER, 1883, 60)
    client.subscribe(TOPIC_POT)
    client.subscribe(TOPIC_LDR)
    client.loop_forever()

threading.Thread(target=mqtt_thread, daemon=True).start()

# MQTT publisher (untuk kontrol LED)
mqtt_pub = mqtt.Client()
mqtt_pub.connect(BROKER, 1883, 60)


# DASHBOARD UI
app = Dash(__name__)
app.title = "IoT Dashboard - Potensiometer, LDR & LED"

app.layout = html.Div([
    html.H2("IoT Dashboard - Potensiometer, LDR & LED (ESP32 + MQTT)", style={"textAlign": "center"}),
    html.P("Monitoring dua sensor (Potensiometer & LDR) dan kontrol LED secara real-time.", style={"textAlign": "center"}),

    # Tombol kontrol LED
    html.Div([
        html.Button("LED ON", id="btn-on", n_clicks=0, style={"margin": "5px"}),
        html.Button("LED OFF", id="btn-off", n_clicks=0, style={"margin": "5px"}),
        html.Span(id="status-led", children=f"LED Status: {latest_led_state}", 
                  style={"marginLeft": "10px", "fontWeight": "bold"})
    ], style={"textAlign": "center"}),

    # Dua gauge: Potensiometer & LDR
    html.Div([
        dcc.Graph(id='gauge-pot', style={"width": "45%", "display": "inline-block"}),
        dcc.Graph(id='gauge-ldr', style={"width": "45%", "display": "inline-block"})
    ], style={"textAlign": "center"}),

    # Dua grafik: Potensiometer & LDR
    html.Div([
        dcc.Graph(id='graph-pot', style={"width": "48%", "display": "inline-block"}),
        dcc.Graph(id='graph-ldr', style={"width": "48%", "display": "inline-block"})
    ], style={"textAlign": "center"}),

    # Interval update
    dcc.Interval(
        id='update-interval',
        interval=2000,  # setiap 2 detik
        n_intervals=0
    )
])


# CALLBACK: update semua grafik & gauge
@app.callback(
    [Output('gauge-pot', 'figure'),
     Output('gauge-ldr', 'figure'),
     Output('graph-pot', 'figure'),
     Output('graph-ldr', 'figure')],
    Input('update-interval', 'n_intervals')
)
def update_dashboard(n):
    # Gauge Potensiometer
    gauge_pot = go.Figure(go.Indicator(
        mode="gauge+number",
        value=latest_pot_value,
        title={'text': "Potensiometer (0–4095)"},
        gauge={
            'axis': {'range': [0, 4095]},
            'bar': {'color': "lime"},
            'steps': [
                {'range': [0, 1500], 'color': "darkred"},
                {'range': [1500, 3000], 'color': "orange"},
                {'range': [3000, 4095], 'color': "green"}
            ]
        }
    ))
    gauge_pot.update_layout(height=300, template="plotly_dark")

    # Gauge LDR
    gauge_ldr = go.Figure(go.Indicator(
        mode="gauge+number",
        value=latest_ldr_value,
        title={'text': "LDR (Cahaya)"},
        gauge={
            'axis': {'range': [0, 4095]},
            'bar': {'color': "yellow"},
            'steps': [
                {'range': [0, 1500], 'color': "darkblue"},
                {'range': [1500, 3000], 'color': "lightblue"},
                {'range': [3000, 4095], 'color': "yellow"}
            ]
        }
    ))
    gauge_ldr.update_layout(height=300, template="plotly_dark")

    # Grafik Potensiometer
    fig_pot = go.Figure()
    if not data.empty:
        fig_pot.add_trace(go.Scatter(
            x=data["time"], y=data["pot_value"],
            mode='lines+markers', name='Potensiometer', line=dict(color='cyan')
        ))
    fig_pot.update_layout(title="Nilai Potensiometer (Real-time)",
                          xaxis_title="Waktu", yaxis_title="Nilai (0–4095)",
                          template="plotly_dark")

    # Grafik LDR
    fig_ldr = go.Figure()
    if not data.empty:
        fig_ldr.add_trace(go.Scatter(
            x=data["time"], y=data["ldr_value"],
            mode='lines+markers', name='LDR', line=dict(color='gold')
        ))
    fig_ldr.update_layout(title="Nilai LDR (Cahaya) Real-time",
                          xaxis_title="Waktu", yaxis_title="Nilai (0–4095)",
                          template="plotly_dark")

    return gauge_pot, gauge_ldr, fig_pot, fig_ldr


# CALLBACK: kontrol LED
@app.callback(
    Output("status-led", "children"),
    [Input("btn-on", "n_clicks"), Input("btn-off", "n_clicks")],
    prevent_initial_call=True
)
def led_control(on_clicks, off_clicks):
    global latest_led_state
    ctx = dash.callback_context
    if not ctx.triggered:
        raise dash.exceptions.PreventUpdate

    button_id = ctx.triggered[0]['prop_id'].split('.')[0]
    if button_id == "btn-on":
        mqtt_pub.publish(TOPIC_LED, "ON")
        latest_led_state = "ON"
    elif button_id == "btn-off":
        mqtt_pub.publish(TOPIC_LED, "OFF")
        latest_led_state = "OFF"

    return f"LED Status: {latest_led_state}"


# Jalankan server
if __name__ == "__main__":
    app.run(debug=True)
