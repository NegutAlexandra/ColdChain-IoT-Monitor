import csv
import os
from datetime import datetime
from fastapi import FastAPI
from fastapi.responses import HTMLResponse
from pydantic import BaseModel

app = FastAPI(title="ColdChain IoT Server")

CSV_FILE = "sensor_data.csv"
latest_data = {
    "timestamp": "No readings yet",
    "t_ext": 0.0,
    "h_ext": 0.0,
    "t_int": 0.0,
    "h_int": 0.0,
    "delta_t": 0.0,
    "total_samples": 0,
}

# Initialize the CSV file with headers if it does not exist
if not os.path.exists(CSV_FILE):
    with open(CSV_FILE, mode="w", newline="", encoding="utf-8") as f:
        writer = csv.writer(f)
        writer.writerow(["timestamp", "t_ext", "h_ext", "t_int", "h_int", "delta_t"])


class SensorPayload(BaseModel):
    t_ext: float
    h_ext: float
    t_int: float
    h_int: float


@app.post("/api/telemetry")
def receive_telemetry(payload: SensorPayload):
    now_str = datetime.now().strftime("%Y-%m-%d %H:%M:%S")
    delta_t = round(payload.t_ext - payload.t_int, 2)

    with open(CSV_FILE, mode="a", newline="", encoding="utf-8") as f:
        writer = csv.writer(f)
        writer.writerow([now_str, payload.t_ext, payload.h_ext, payload.t_int, payload.h_int, delta_t])

    with open(CSV_FILE, mode="r", encoding="utf-8") as f:
        total_rows = max(0, sum(1 for _ in f) - 1)

    latest_data.update({
        "timestamp": now_str,
        "t_ext": payload.t_ext,
        "h_ext": payload.h_ext,
        "t_int": payload.t_int,
        "h_int": payload.h_int,
        "delta_t": delta_t,
        "total_samples": total_rows,
    })

    print(f"[{now_str}] EXT: {payload.t_ext}°C ({payload.h_ext}%) | INT: {payload.t_int}°C ({payload.h_int}%) | ΔT: {delta_t}°C")

    status_ai = "OK" if payload.t_int <= 8.0 else ("WARNING" if payload.t_int <= 15.0 else "ALARM")
    return {"status": "saved", "ai_alert": status_ai}


@app.get("/", response_class=HTMLResponse)
def dashboard():
    return f"""
    <html>
      <head>
        <meta http-equiv="refresh" content="2">
        <title>ColdChain IoT Monitor</title>
        <style>
          body {{ font-family: Arial, sans-serif; background: #0f172a; color: #f8fafc; padding: 30px; }}
          .card {{ background: #1e293b; padding: 20px; border-radius: 10px; max-width: 520px; margin: auto; }}
          h2 {{ color: #38bdf8; margin-top: 0; }}
          .val {{ font-size: 1.3em; margin: 10px 0; }}
          .meta {{ color: #94a3b8; font-size: 0.9em; margin-top: 15px; }}
        </style>
      </head>
      <body>
        <div class="card">
          <h2>ColdChain IoT — Live Telemetry</h2>
          <div class="val"><b>Interior (Cargo):</b> {latest_data['t_int']} °C &nbsp;|&nbsp; {latest_data['h_int']} %</div>
          <div class="val"><b>Exterior (Ambient):</b> {latest_data['t_ext']} °C &nbsp;|&nbsp; {latest_data['h_ext']} %</div>
          <div class="val"><b>Thermal Gradient (ΔT):</b> {latest_data['delta_t']} °C</div>
          <div class="meta">
            Last update: {latest_data['timestamp']}<br>
            Records saved in <code>{CSV_FILE}</code>: <b>{latest_data['total_samples']}</b>
          </div>
        </div>
      </body>
    </html>
    """