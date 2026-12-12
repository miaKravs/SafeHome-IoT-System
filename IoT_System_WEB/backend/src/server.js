
import express from "express";
import cors from "cors";
import dotenv from "dotenv";

dotenv.config();

const { default: telemetryRoutes } = await import("./routes/telemetry.js");
const { default: commandRoutes } = await import("./routes/commands.js");
const { default: mqttClient } = await import("./config/mqtt.js");

const app = express();
const PORT = process.env.PORT || 3001;

app.use(cors({
    origin: process.env.FRONTEND_URL || "http://localhost:5173",
}));

app.use(express.json());

app.get("/api/health", (req, res) => {
    res.json({
        success: true,
        message: "IoT System backend is running.",
        mqttConnected: mqttClient.connected,
        timestamp: new Date().toISOString(),
    });
});

app.use("/api/telemetry", telemetryRoutes);
app.use("/api/commands", commandRoutes);

app.listen(PORT, () => {
    console.log(`IoT System backend running on http://localhost:${PORT}`);
});
