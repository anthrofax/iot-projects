from dash import Dash, html, dcc
from dash.dependencies import Input, Output
import plotly.graph_objects as go
import random

app = Dash(__name__)

app.layout = html.Div([
    html.H2("Monitoring Suhu IoT"),
    dcc.Graph(id='grafik-suhu'),
    dcc.Interval(
        id='interval-update',
        interval=5000,  # update tiap 5 detik
        n_intervals=0
    )
])

@app.callback(
    Output('grafik-suhu', 'figure'),
    Input('interval-update', 'n_intervals')
)
def update_graph(n):
    suhu = [random.uniform(25, 35) for _ in range(30)]
    fig = go.Figure(go.Scatter(y=suhu, mode='lines+markers', name='Suhu (°C)'))
    fig.update_layout(title='Data Suhu Real-time', yaxis_title='°C')
    return fig

if __name__ == '__main__':
    app.run(debug=True)
