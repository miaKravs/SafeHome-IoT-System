
import mqtt from "mqtt";
import fs from "node:fs";
import path from "node:path";
import { fileURLToPath } from "node:url";

const currentDir = path.dirname(fileURLToPath(import.meta.url));
const certificatesDir = path.resolve(currentDir, "../../certificates");

const endpoint = process.env.AWS_IOT_ENDPOINT;
const port = Number(process.env.AWS_IOT_PORT || 8883);
const clientId = process.env.AWS_IOT_CLIENT_ID;

if (!endpoint || !clientId) {
    throw new Error("AWS IoT endpoint or client ID is missing in .env");
}

const client = mqtt.connect(`mqtts://${endpoint}:${port}`, {
    key: fs.readFileSync(path.join(certificatesDir, "private.pem.key")),
    cert: fs.readFileSync(path.join(certificatesDir, "device.pem.crt")),
    ca: fs.readFileSync(path.join(certificatesDir, "AmazonRootCA1.pem")),
    clientId,
    protocolVersion: 4,
    clean: true,
    reconnectPeriod: 5000,
    connectTimeout: 30000,
    rejectUnauthorized: true,
});

export default client;
