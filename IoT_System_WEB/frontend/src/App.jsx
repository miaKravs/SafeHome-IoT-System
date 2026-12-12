
import { useEffect, useRef, useState } from "react";
import "./App.css";

const API_URL = "http://localhost:3001";

const initialReadings = [
    { time: "00:00", value: 21.8 },
    { time: "04:00", value: 22.4 },
    { time: "08:00", value: 22.1 },
    { time: "10:00", value: 23.2 },
    { time: "12:00", value: 24.5 },
    { time: "14:00", value: 23.8 },
    { time: "16:00", value: 24.3 },
    { time: "18:00", value: 23.9 },
    { time: "20:00", value: 24.2 },
];



function TemperatureChart({ readings }) {
    if (!readings || readings.length === 0) {
        return (
            <div className="chart-empty">
                Waiting for temperature measurements...
            </div>
        );
    }

    const values = readings.map((item) => Number(item.temperature));

    let min = Math.floor(Math.min(...values));
    let max = Math.ceil(Math.max(...values));

    if (min === max) {
        min -= 1;
        max += 1;
    }

    const ticks = [];

    for (let value = max; value >= min; value--) {
        ticks.push(value);
    }

    const chartTop = 30;
    const chartBottom = 145;
    const chartHeight = chartBottom - chartTop;

    const getY = (temperature) =>
        chartBottom -
        ((Number(temperature) - min) / (max - min)) * chartHeight;

    const getX = (index) =>
        readings.length === 1
            ? 275
            : 35 + (index / (readings.length - 1)) * 500;

    const points = readings
        .map((item, index) =>
            `${getX(index)},${getY(item.temperature)}`
        )
        .join(" ");

    return (
        <div className="chart-wrap">
            <div className="chart-labels">
                {ticks.map((value) => (
                    <span key={value}>{value}°C</span>
                ))}
            </div>

            <svg
                viewBox="0 0 550 180"
                className="chart"
                role="img"
                aria-label="Temperature history from PSoC 6"
            >
                {ticks.map((value) => (
                    <line
                        key={value}
                        x1="25"
                        y1={getY(value)}
                        x2="535"
                        y2={getY(value)}
                        className="chart-grid"
                    />
                ))}

                <polyline
                    points={points}
                    className="chart-line"
                />

                {readings.map((item, index) => (
                    <circle
                        key={`${item.timestamp}-${index}`}
                        cx={getX(index)}
                        cy={getY(item.temperature)}
                        r="3.5"
                        className="chart-dot"
                    />
                ))}
            </svg>

            <div className="chart-times">
                <span>
                    {new Date(readings[0].timestamp).toLocaleTimeString(
                        "en-GB",
                        { hour: "2-digit", minute: "2-digit" }
                    )}
                </span>

                <span>
                    {new Date(
                        readings[readings.length - 1].timestamp
                    ).toLocaleTimeString(
                        "en-GB",
                        { hour: "2-digit", minute: "2-digit" }
                    )}
                </span>
            </div>
        </div>
    );
}


function App() {
    const [temperatureLimit, setTemperatureLimit] = useState("25");
    const [telemetry, setTelemetry] = useState(null);
    const [history, setHistory] = useState([]);
    const [connectionStatus, setConnectionStatus] = useState("Connecting...");
    const [commandStatus, setCommandStatus] = useState("");

    // Prevent the input value from being overwritten during polling.
    const limitInitialized = useRef(false);

    // Get real telemetry from the backend.
    useEffect(() => {
        let active = true;

        async function fetchTelemetry() {
            try {
                const response = await fetch(
                    `${API_URL}/api/telemetry/latest`
                );

                if (!response.ok) {
                    throw new Error("Waiting for telemetry");
                }

                const result = await response.json();

                if (active && result.success) {
                    setTelemetry(result.data);
                    setConnectionStatus("Connected");

                    if (!limitInitialized.current) {
                        setTemperatureLimit(
                            String(result.data.temperature_limit)
                        );

                        limitInitialized.current = true;
                    }
                }
                const historyResponse = await fetch(
                    `${API_URL}/api/telemetry/history`
                );

                if (historyResponse.ok) {
                    const historyResult = await historyResponse.json();

                    if (historyResult.success && active) {
                        setHistory(historyResult.data);
                    }
                }
            } catch {
                if (active) {
                    setConnectionStatus("Disconnected");
                }
            }
        }

        fetchTelemetry();

        const interval = setInterval(fetchTelemetry, 2000);

        return () => {
            active = false;
            clearInterval(interval);
        };
    }, []);

    // Current values received from PSoC 6.
    const temperature = telemetry?.temperature ?? 0;
    const appliedLimit = telemetry?.temperature_limit ?? 25;

    const motionDetected =
        telemetry?.motion !== undefined &&
        telemetry.motion !== "IDLE";

    const alarmActive = telemetry?.alarm_active ?? false;
    const ledColor = telemetry?.led ?? "OFF";

    // Send a new temperature limit to the device.
    async function applyLimit() {
        const value = Number(temperatureLimit);

        if (
            !Number.isFinite(value) ||
            value < 0 ||
            value > 100
        ) {
            setCommandStatus(
                "Enter a temperature limit between 0 and 100."
            );
            return;
        }

        try {
            const response = await fetch(`${API_URL}/api/commands`, {
                method: "POST",
                headers: {
                    "Content-Type": "application/json",
                },
                body: JSON.stringify({
                    type: "set_limit",
                    value,
                }),
            });

            const result = await response.json();

            if (!response.ok) {
                throw new Error(
                    result.message || "Command failed."
                );
            }

            setCommandStatus(
                "Temperature limit command sent."
            );
        } catch (error) {
            setCommandStatus(error.message);
        }
    }

    // Send alarm acknowledgement to the device.
    async function acknowledgeAlarm() {
        try {
            const response = await fetch(`${API_URL}/api/commands`, {
                method: "POST",
                headers: {
                    "Content-Type": "application/json",
                },
                body: JSON.stringify({
                    type: "acknowledge",
                }),
            });

            const result = await response.json();

            if (!response.ok) {
                throw new Error(
                    result.message || "Acknowledgement failed."
                );
            }

            setCommandStatus(
                "Alarm acknowledgement sent."
            );
        } catch (error) {
            setCommandStatus(error.message);
        }
    }

    return (
        <div className="app-shell">
            <aside className="sidebar">
                <div className="brand">
                    <div className="brand-icon">⌁</div>

                    <div>
                        <strong>IoT System</strong>
                        <span>SMART MONITORING</span>
                    </div>
                </div>

                <div className="nav-heading">WORKSPACE</div>

                <nav className="navigation">
                    <a className="nav-item active" href="#dashboard">
                        <span>▦</span> Dashboard
                    </a>

                    <a className="nav-item" href="#sensors">
                        <span>⌁</span> Sensors
                    </a>

                    <a className="nav-item" href="#history">
                        <span>◷</span> History
                    </a>

                    <a className="nav-item" href="#alerts">
                        <span>♧</span> Alerts
                    </a>
                </nav>

                <div className="sidebar-bottom">
                    <div className="connection-card">
                        <span className="connection-dot" />

                        <div>
                            <strong>
                                {connectionStatus === "Connected"
                                    ? "System online"
                                    : "System offline"}
                            </strong>

                            <span>{connectionStatus}</span>
                        </div>
                    </div>

                    <div className="profile">
                        <div className="avatar">I</div>

                        <div>
                            <strong>IoT Dashboard</strong>
                            <span>Administrator</span>
                        </div>

                        <span className="profile-menu">···</span>
                    </div>
                </div>
            </aside>

            <main className="main-content" id="dashboard">
                <header className="topbar">
                    <div>
                        <div className="breadcrumb">
                            Workspace <span>/</span> Dashboard
                        </div>

                        <h1>Dashboard</h1>

                        <p className="subtitle">
                            Monitor your environment in real time.
                        </p>
                    </div>

                    <div className="topbar-right">
                        <div className="live-indicator">
                            <span /> Live monitoring
                        </div>

                        <div className="date-label">
                            LIVE DATA
                        </div>
                    </div>
                </header>

                <section className="welcome-row">
                    <div>
                        <h2>Overview</h2>

                        <p>
                            Here’s what’s happening with your device today.
                        </p>
                    </div>

                    <div className="device-pill">
                        <span className="connection-dot" />
                        PSoC 6 · {connectionStatus}
                    </div>
                </section>

                <section className="stats-grid" id="sensors">
                    <article className="stat-card">
                        <div className="stat-top">
                            <span className="stat-icon temperature-icon">
                                °
                            </span>

                            <span className="card-tag">
                                TEMPERATURE
                            </span>
                        </div>

                        <div className="stat-value">
                            {temperature.toFixed(1)}
                            <small>°C</small>
                        </div>

                        <div className="stat-foot">
                            <span
                                className={`status-dot ${
                                    alarmActive ? "red" : "green"
                                }`}
                            />

                            {alarmActive
                                ? "Above temperature limit"
                                : "Normal range"}
                        </div>
                    </article>

                    <article className="stat-card">
                        <div className="stat-top">
                            <span className="stat-icon motion-icon">
                                ⌁
                            </span>

                            <span className="card-tag">
                                MOTION SENSOR
                            </span>
                        </div>

                        <div className="stat-value text-value">
                            {motionDetected ? "Detected" : "No motion"}
                        </div>

                        <div className="stat-foot">
                            <span className="status-dot green" />

                            {motionDetected
                                ? "Movement detected"
                                : "Area is clear"}
                        </div>
                    </article>

                    <article className="stat-card">
                        <div className="stat-top">
                            <span className="stat-icon alarm-icon">
                                ◎
                            </span>

                            <span className="card-tag">
                                ALARM STATUS
                            </span>
                        </div>

                        <div className="stat-value text-value">
                            {alarmActive ? "Active" : "All clear"}
                        </div>

                        <div className="stat-foot">
                            <span
                                className={`status-dot ${
                                    alarmActive ? "red" : "green"
                                }`}
                            />

                            {alarmActive
                                ? "Temperature above limit"
                                : "No active alerts"}
                        </div>
                    </article>

                    <article className="stat-card">
                        <div className="stat-top">
                            <span className="stat-icon led-icon">
                                ◉
                            </span>

                            <span className="card-tag">
                                RGB LED
                            </span>
                        </div>

                        <div className="stat-value text-value">
                            {ledColor}
                        </div>

                        <div className="stat-foot">
                            <span className="status-dot green" />
                            Current LED state
                        </div>
                    </article>
                </section>

                <section className="content-grid">
                    <article className="panel history-panel" id="history">
                        <div className="panel-heading">
                            <div>
                                <h3>Temperature history</h3>

                                <p>
                                    Live temperature readings from your device
                                </p>
                            </div>

                            <span className="period-select">
                                Last 24 hours⌄
                            </span>
                        </div>

                        <div className="chart-summary">
                            <strong>
                                {temperature.toFixed(1)}°C
                            </strong>

                            <span>
                                <i /> Current temperature
                            </span>
                        </div>

                        <TemperatureChart readings={history} />
                    </article>

                    <article className="panel limit-panel">
                        <div className="panel-heading">
                            <div>
                                <h3>Temperature limit</h3>

                                <p>
                                    Configure your alarm threshold
                                </p>
                            </div>

                            <span className="settings-symbol">
                                ⚙
                            </span>
                        </div>

                        <div className="limit-display">
                            <strong>
                                {appliedLimit.toFixed(1)}°
                            </strong>

                            <span>CELSIUS</span>
                        </div>

                        <label
                            className="field-label"
                            htmlFor="temperature-limit"
                        >
                            New temperature limit
                        </label>

                        <div className="input-row">
                            <input
                                id="temperature-limit"
                                type="number"
                                min="0"
                                max="100"
                                step="0.5"
                                value={temperatureLimit}
                                onChange={(event) =>
                                    setTemperatureLimit(event.target.value)
                                }
                            />

                            <span>°C</span>
                        </div>

                        <button
                            className="primary-button"
                            onClick={applyLimit}
                        >
                            Apply limit <span>→</span>
                        </button>

                        <p className="helper-text">
                            The alarm activates when temperature exceeds
                            this value.
                        </p>

                        {commandStatus && (
                            <p className="helper-text">
                                {commandStatus}
                            </p>
                        )}
                    </article>
                </section>

                <section className="bottom-grid">
                    <article className="panel alert-panel" id="alerts">
                        <div className="panel-heading">
                            <div>
                                <h3>Alerts & notifications</h3>

                                <p>Current system events</p>
                            </div>

                            <span className="muted-count">
                                {alarmActive ? "01" : "00"}
                            </span>
                        </div>

                        <div
                            className={`alert-row ${
                                alarmActive ? "alert-danger" : ""
                            }`}
                        >
                            <span className="alert-symbol">
                                {alarmActive ? "!" : "✓"}
                            </span>

                            <div className="alert-copy">
                                <strong>
                                    {alarmActive
                                        ? "Temperature threshold exceeded"
                                        : "No active alerts"}
                                </strong>

                                <span>
                                    {alarmActive
                                        ? "Temperature is above the configured limit."
                                        : "Your environment is currently within configured limits."}
                                </span>
                            </div>

                            <span className="alert-time">
                                Now
                            </span>
                        </div>

                        <button
                            className="secondary-button"
                            onClick={acknowledgeAlarm}
                            disabled={!alarmActive}
                        >
                            Acknowledge alarm
                        </button>

                        {commandStatus && (
                            <p className="helper-text">
                                {commandStatus}
                            </p>
                        )}
                    </article>

                    <article className="panel device-panel">
                        <div className="panel-heading">
                            <div>
                                <h3>Device information</h3>

                                <p>Connected hardware</p>
                            </div>

                            <span className="device-symbol">
                                ⌘
                            </span>
                        </div>

                        <div className="device-info-row">
                            <span>Device</span>
                            <strong>PSoC 6 Wi-Fi</strong>
                        </div>

                        <div className="device-info-row">
                            <span>Connection</span>

                            <strong
                                className={
                                    connectionStatus === "Connected"
                                        ? "online-text"
                                        : ""
                                }
                            >
                                ● {connectionStatus}
                            </strong>
                        </div>

                        <div className="device-info-row">
                            <span>Data source</span>
                            <strong>AWS IoT Core</strong>
                        </div>

                        <div className="device-info-row">
                            <span>Update interval</span>
                            <strong>2 seconds</strong>
                        </div>
                    </article>
                </section>

                <footer className="footer">
                    <span>
                        IoT System
                        <span className="footer-separator"> · </span>
                        Environmental Monitoring
                    </span>

                    <span>
                        Live device telemetry
                    </span>
                </footer>
            </main>
        </div>
    );
}

export default App;
