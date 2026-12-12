
import express from "express";
import {
    getLatestTelemetry,
    getTelemetryHistory,
} from "../services/mqttService.js";

const router = express.Router();

router.get("/latest", (req, res) => {
    const telemetry = getLatestTelemetry();

    if (!telemetry) {
        return res.status(404).json({
            success: false,
            message: "No telemetry data received yet.",
        });
    }

    res.json({
        success: true,
        data: telemetry,
    });
});

router.get("/history", (req, res) => {
    res.json({
        success: true,
        data: getTelemetryHistory(),
    });
});

export default router;
