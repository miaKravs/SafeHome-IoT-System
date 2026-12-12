
import express from "express";
import { sendCommand } from "../services/mqttService.js";

const router = express.Router();

router.post("/", async (req, res) => {
    const { type, value } = req.body;

    let command;

    if (type === "acknowledge") {
        command = "ACK";
    } else if (type === "set_limit") {
        const limit = Number(value);

        if (!Number.isFinite(limit) || limit < 0 || limit > 100) {
            return res.status(400).json({
                success: false,
                message: "Temperature limit must be between 0 and 100.",
            });
        }

        command = `LIMIT=${limit}`;
    } else {
        return res.status(400).json({
            success: false,
            message: "Unknown command type.",
        });
    }

    try {
        await sendCommand(command);

        res.json({
            success: true,
            message: "Command sent successfully.",
            command,
        });
    } catch (error) {
        res.status(503).json({
            success: false,
            message: error.message,
        });
    }
});

export default router;
