import java.io.*;
import java.net.*;
import java.nio.charset.StandardCharsets;

/**
 * Minimal MQTT 3.1.1 client using raw sockets.
 * Tests if the broker delivers messages at all.
 */
public class MqttTest3 {
    public static void main(String[] args) throws Exception {
        System.out.println("=== Raw Socket MQTT Test ===");

        Socket socket = new Socket("127.0.0.1", 1883);
        socket.setSoTimeout(10000);
        OutputStream out = socket.getOutputStream();
        InputStream in = socket.getInputStream();

        // CONNECT packet
        byte[] clientId = "RawTest".getBytes(StandardCharsets.UTF_8);
        byte[] varHeader = new byte[]{
            0x00, 0x04, 'M', 'Q', 'T', 'T',  // Protocol Name
            0x04,                               // Protocol Level (3.1.1)
            0x02,                               // Connect Flags (Clean Session)
            0x00, 0x3C                          // Keep Alive (60s)
        };
        byte[] payload = new byte[2 + clientId.length];
        payload[0] = 0x00;
        payload[1] = (byte) clientId.length;
        System.arraycopy(clientId, 0, payload, 2, clientId.length);

        int remainingLength = varHeader.length + payload.length;
        byte[] connectPacket = buildPacket(0x10, remainingLength, varHeader, payload);
        out.write(connectPacket);
        out.flush();
        System.out.println("[1] CONNECT sent");

        // Read CONNACK
        byte[] connack = readPacket(in);
        if (connack != null && connack[0] == 0x20) {
            System.out.println("[2] CONNACK received, rc=" + connack[3]);
        } else {
            System.out.println("[2] Unexpected: " + (connack != null ? String.format("0x%02X", connack[0]) : "null"));
        }

        // SUBSCRIBE to /store/data
        byte[] topic = "/store/data".getBytes(StandardCharsets.UTF_8);
        byte[] subVarHeader = new byte[]{0x00, 0x01}; // Packet ID = 1
        byte[] subPayload = new byte[2 + topic.length];
        subPayload[0] = 0x00;
        subPayload[1] = (byte) topic.length;
        System.arraycopy(topic, 0, subPayload, 2, topic.length);
        subPayload[subPayload.length - 1] = 0x01; // QoS 1

        int subRemaining = subVarHeader.length + subPayload.length;
        byte[] subPacket = buildPacket(0x82, subRemaining, subVarHeader, subPayload);
        out.write(subPacket);
        out.flush();
        System.out.println("[3] SUBSCRIBE sent");

        // Read SUBACK
        byte[] suback = readPacket(in);
        if (suback != null && suback[0] == 0x90) {
            System.out.println("[4] SUBACK received, rc=" + suback[4]);
        } else {
            System.out.println("[4] Unexpected: " + (suback != null ? String.format("0x%02X", suback[0]) : "null"));
        }

        System.out.println("[5] Subscribed! Waiting for messages... (publish from another terminal)");

        // Listen for messages for 20 seconds
        long start = System.currentTimeMillis();
        int msgCount = 0;
        while (System.currentTimeMillis() - start < 20000) {
            try {
                byte[] pkt = readPacket(in);
                if (pkt != null) {
                    if ((pkt[0] & 0xF0) == 0x30) {
                        // PUBLISH
                        msgCount++;
                        int topicLen = ((pkt[2] & 0xFF) << 8) | (pkt[3] & 0xFF);
                        String topicName = new String(pkt, 4, topicLen, StandardCharsets.UTF_8);
                        String message = new String(pkt, 4 + topicLen, pkt.length - 4 - topicLen, StandardCharsets.UTF_8);
                        System.out.println("[MSG #" + msgCount + "] topic=" + topicName + " payload=" + message);
                    } else if (pkt[0] == (byte) 0xD0) {
                        // PINGRESP
                    } else {
                        System.out.println("[PKT] type=0x" + String.format("%02X", pkt[0]));
                    }
                }
            } catch (SocketTimeoutException e) {
                // send PINGREQ
                out.write(new byte[]{(byte) 0xC0, 0x00});
                out.flush();
            }
        }

        System.out.println("[6] Total messages received: " + msgCount);
        socket.close();
    }

    static byte[] buildPacket(int type, int remainingLength, byte[] varHeader, byte[] payload) {
        ByteArrayOutputStream baos = new ByteArrayOutputStream();
        baos.write(type);
        // encode remaining length
        int rl = remainingLength;
        do {
            int encodedByte = rl % 128;
            rl /= 128;
            if (rl > 0) encodedByte |= 0x80;
            baos.write(encodedByte);
        } while (rl > 0);
        baos.write(varHeader, 0, varHeader.length);
        baos.write(payload, 0, payload.length);
        return baos.toByteArray();
    }

    static byte[] readPacket(InputStream in) throws IOException {
        int firstByte = in.read();
        if (firstByte < 0) return null;

        int multiplier = 1;
        int remainingLength = 0;
        int encodedByte;
        do {
            encodedByte = in.read();
            remainingLength += (encodedByte & 0x7F) * multiplier;
            multiplier *= 128;
        } while ((encodedByte & 0x80) != 0);

        byte[] packet = new byte[1 + 4 + remainingLength]; // max 4 bytes for RL
        packet[0] = (byte) firstByte;
        int idx = 1;
        // re-encode remaining length into packet
        int rl = remainingLength;
        byte[] rlBytes = new byte[4];
        int rlLen = 0;
        do {
            int b = rl % 128;
            rl /= 128;
            if (rl > 0) b |= 0x80;
            rlBytes[rlLen++] = (byte) b;
        } while (rl > 0);
        System.arraycopy(rlBytes, 0, packet, 1, rlLen);

        byte[] data = new byte[remainingLength];
        int totalRead = 0;
        while (totalRead < remainingLength) {
            int n = in.read(data, totalRead, remainingLength - totalRead);
            if (n < 0) break;
            totalRead += n;
        }
        System.arraycopy(data, 0, packet, 1 + rlLen, remainingLength);

        byte[] result = new byte[1 + rlLen + remainingLength];
        System.arraycopy(packet, 0, result, 0, result.length);
        return result;
    }
}
