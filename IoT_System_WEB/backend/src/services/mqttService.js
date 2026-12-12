
import client from "../config/mqtt.js";

const TELEMETRY_TOPIC = "safehome/telemetry";
const COMMANDS_TOPIC = "safehome/commands";

const telemetryHistory = [];
let latestTelemetry = null;

client.on("connect", () => {
    console.log("Connected to AWS IoT Core.");

    client.subscribe(TELEMETRY_TOPIC, { qos: 0 }, (error) => {
        if (error) {
            console.error("MQTT subscription failed:", error.message);
            return;
        }

        console.log(`Subscribed to ${TELEMETRY_TOPIC}`);
    });
});

client.on("message", (topic, message) => {
    if (topic !== TELEMETRY_TOPIC) return;

    try {
        const data = JSON.parse(message.toString());

        const temperature = Number(data.temperature);
        const temperatureLimit = Number(data.temperature_limit);

        if (
            !Number.isFinite(temperature) ||
            !Number.isFinite(temperatureLimit) ||
            typeof data.motion !== "string" ||
            typeof data.led !== "string"
        ) {
            console.error("Invalid telemetry payload.");
            return;
        }

        latestTelemetry = {
            temperature,
            temperature_limit: temperatureLimit,
            motion: data.motion,
            led: data.led,
            sensor_ready: Boolean(data.sensor_ready),
            alarm_active: Boolean(data.alarm_active),
            timestamp: new Date().toISOString(),
        };

        telemetryHistory.push(latestTelemetry);

        const cutoff = Date.now() - 24 * 60 * 60 * 1000;

        while (
            telemetryHistory.length > 0 &&
            new Date(telemetryHistory[0].timestamp).getTime() < cutoff
            ) {
            telemetryHistory.shift();
        }

        console.log("Telemetry received:", latestTelemetry);
    } catch (error) {
        console.error("Could not parse telemetry:", error.message);
    }
});

client.on("error", (error) => {
    console.error("MQTT error:", error.message);
});

client.on("reconnect", () => {
    console.log("Reconnecting to AWS IoT Core...");
});

export function getLatestTelemetry() {
    return latestTelemetry;
}

export function getTelemetryHistory() {
    return telemetryHistory;
}

export function sendCommand(command) {
    return new Promise((resolve, reject) => {
        if (!client.connected) {
            reject(new Error("MQTT client is not connected to AWS."));
            return;
        }

        client.publish(COMMANDS_TOPIC, command, { qos: 0 }, (error) => {
            if (error) {
                reject(error);
                return;
            }

            console.log("Command published:", command);
            resolve();
        });
    });
}
