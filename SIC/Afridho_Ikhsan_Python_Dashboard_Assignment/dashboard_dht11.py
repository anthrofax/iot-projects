from dash import Dash, html, dcc
from dash.dependencies import Input, Output
import plotly.graph_objects as go
import pandas as pd
import paho.mqtt.client as mqtt
import threading
import json
import dash

# --- KONFIGURASI MQTT ---
BROKER = "broker.hivemq.com"
TOPIC_DHT = "sic/dibimbing/parallax/afridho/pub/dht"  
TOPIC_LED = "sic/dibimbing/parallax/afridho/sub/led"  

# --- Data awal ---
data = pd.DataFrame(columns=["time", "temperature", "humidity"])
latest_led_state = "OFF"
latest_temp = 0.0
latest_hum = 0.0

# --- MQTT CALLBACK ---
def on_message(client, userdata, msg):
    global data, latest_temp, latest_hum
    try:
        topic = msg.topic
        payload = msg.payload.decode()
        
        if topic == TOPIC_DHT:
            # Parse JSON payload
            parsed = json.loads(payload)
            temp = float(parsed["temp"])
            hum = float(parsed["hum"])
            now = pd.Timestamp.now()

            latest_temp = temp
            latest_hum = hum

            # Tambahkan ke DataFrame
            new_data = pd.DataFrame({
                "time": [now],
                "temperature": [temp],
                "humidity": [hum]
            })
            data = pd.concat([data, new_data]).tail(100)  # Simpan 100 data terakhir

    except Exception as e:
        print(f"Error parsing message: {e}")

# --- MQTT THREAD (untuk subscribe) ---
def mqtt_thread():
    client = mqtt.Client()
    client.on_message = on_message
    client.connect(BROKER, 1883, 60)
    client.subscribe(TOPIC_DHT)
    client.loop_forever()

threading.Thread(target=mqtt_thread, daemon=True).start()

# --- MQTT PUBLISHER (untuk kontrol LED) ---
mqtt_pub = mqtt.Client()
mqtt_pub.connect(BROKER, 1883, 60)

# --- DASHBOARD UI ---
app = Dash(__name__)
app.title = "IoT Dashboard - DHT11 & LED Control"

app.layout = html.Div([
    html.H2("IoT Dashboard - DHT11 & LED Control (ESP32 + MQTT)", style={"textAlign": "center"}),
    html.P("Monitoring suhu dan kelembaban secara real-time, serta kontrol LED.", style={"textAlign": "center"}),

    # Tombol kontrol LED
    html.Div([
        html.Button("LED ON", id="btn-on", n_clicks=0, style={"margin": "5px", "backgroundColor": "green", "color": "white"}),
        html.Button("LED OFF", id="btn-off", n_clicks=0, style={"margin": "5px", "backgroundColor": "red", "color": "white"}),
        html.Span(id="status-led", children=f"LED Status: {latest_led_state}", 
                  style={"marginLeft": "10px", "fontWeight": "bold"})
    ], style={"textAlign": "center"}),

    # Dua gauge: Suhu & Kelembaban
    html.Div([
        dcc.Graph(id='gauge-temp', style={"width": "45%", "display": "inline-block"}),
        dcc.Graph(id='gauge-hum', style={"width": "45%", "display": "inline-block"})
    ], style={"textAlign": "center"}),

    # Dua grafik: Suhu & Kelembaban
    html.Div([
        dcc.Graph(id='graph-temp', style={"width": "48%", "display": "inline-block"}),
        dcc.Graph(id='graph-hum', style={"width": "48%", "display": "inline-block"})
    ], style={"textAlign": "center"}),

    # Interval update
    dcc.Interval(
        id='update-interval',
        interval=2000,  # setiap 2 detik
        n_intervals=0
    )
])

# --- CALLBACK: update semua grafik & gauge ---
@app.callback(
    [Output('gauge-temp', 'figure'),
     Output('gauge-hum', 'figure'),
     Output('graph-temp', 'figure'),
     Output('graph-hum', 'figure')],
    Input('update-interval', 'n_intervals')
)
def update_dashboard(n):
    # Gauge Suhu
    gauge_temp = go.Figure(go.Indicator(
        mode="gauge+number",
        value=latest_temp,
        title={'text': "Suhu (°C)"},
        gauge={
            'axis': {'range': [0, 50]},
            'bar': {'color': "orange"},
            'steps': [
                {'range': [0, 20], 'color': "lightblue"},
                {'range': [20, 30], 'color': "yellow"},
                {'range': [30, 50], 'color': "red"}
            ]
        }
    ))
    gauge_temp.update_layout(height=300, template="plotly_dark")

    # Gauge Kelembaban
    gauge_hum = go.Figure(go.Indicator(
        mode="gauge+number",
        value=latest_hum,
        title={'text': "Kelembaban (%)"},
        gauge={
            'axis': {'range': [0, 100]},
            'bar': {'color': "blue"},
            'steps': [
                {'range': [0, 30], 'color': "darkred"},
                {'range': [30, 70], 'color': "lightgreen"},
                {'range': [70, 100], 'color': "darkblue"}
            ]
        }
    ))
    gauge_hum.update_layout(height=300, template="plotly_dark")

    # Grafik Suhu
    fig_temp = go.Figure()
    if not data.empty:
        fig_temp.add_trace(go.Scatter(
            x=data["time"], y=data["temperature"],
            mode='lines+markers', name='Suhu', line=dict(color='orange')
        ))
    fig_temp.update_layout(title="Suhu Real-time (°C)",
                          xaxis_title="Waktu", yaxis_title="Suhu (°C)",
                          template="plotly_dark")

    # Grafik Kelembaban
    fig_hum = go.Figure()
    if not data.empty:
        fig_hum.add_trace(go.Scatter(
            x=data["time"], y=data["humidity"],
            mode='lines+markers', name='Kelembaban', line=dict(color='blue')
        ))
    fig_hum.update_layout(title="Kelembaban Real-time (%)",
                          xaxis_title="Waktu", yaxis_title="Kelembaban (%)",
                          template="plotly_dark")

    return gauge_temp, gauge_hum, fig_temp, fig_hum

# --- CALLBACK: kontrol LED ---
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

# --- Jalankan server ---
if __name__ == "__main__":
    app.run(debug=True)