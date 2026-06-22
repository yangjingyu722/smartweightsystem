import java.io.*;
import java.net.*;
import java.nio.charset.StandardCharsets;

public class MqttTest4 {
    public static void main(String[] args) throws Exception {
        System.out.println("=== MQTT Debug Test ===");
        Socket socket = new Socket("127.0.0.1", 1883);
        socket.setSoTimeout(5000);
        OutputStream out = socket.getOutputStream();
        InputStream in = socket.getInputStream();

        // CONNECT
        byte[] varHeader = {0x00, 0x04, 'M', 'Q', 'T', 'T', 0x04, 0x02, 0x00, 0x3C};
        byte[] clientId = "DbgTest".getBytes(StandardCharsets.UTF_8);
        byte[] payload = new byte[2 + clientId.length];
        payload[1] = (byte) clientId.length;
        System.arraycopy(clientId, 0, payload, 2, clientId.length);

        out.write(buildPacket(0x10, varHeader.length + payload.length, varHeader, payload));
        out.flush();
        System.out.println("[TX] CONNECT");

        // Read response
        byte[] resp = readRaw(in);
        if (resp != null) {
            System.out.println("[RX] First byte: 0x" + String.format("%02X", resp[0]) + " len=" + resp.length);
            System.out.println("[RX] Hex: " + bytesToHex(resp));
            if (resp[0] == 0x20) {
                System.out.println("[RX] CONNACK rc=" + resp[3]);
            }
        }

        // SUBSCRIBE
        byte[] topic = "/store/data".getBytes(StandardCharsets.UTF_8);
        byte[] subVH = {0x00, 0x01};
        byte[] subPL = new byte[2 + topic.length + 1];
        subPL[1] = (byte) topic.length;
        System.arraycopy(topic, 0, subPL, 2, topic.length);
        subPL[subPL.length - 1] = 0x01;

        out.write(buildPacket(0x82, subVH.length + subPL.length, subVH, subPL));
        out.flush();
        System.out.println("[TX] SUBSCRIBE /store/data");

        // Read SUBACK
        resp = readRaw(in);
        if (resp != null) {
            System.out.println("[RX] First byte: 0x" + String.format("%02X", resp[0]) + " len=" + resp.length);
            System.out.println("[RX] Hex: " + bytesToHex(resp));
        } else {
            System.out.println("[RX] No response (timeout)");
        }

        // Publish a test message from this client to see if we can receive our own
        byte[] pubTopic = "/store/data".getBytes(StandardCharsets.UTF_8);
        byte[] pubPayload = "{\"test\":\"self_pub\"}".getBytes(StandardCharsets.UTF_8);
        byte[] pubVH = new byte[2 + pubTopic.length];
        pubVH[0] = (byte) ((pubTopic.length >> 8) & 0xFF);
        pubVH[1] = (byte) (pubTopic.length & 0xFF);
        System.arraycopy(pubTopic, 0, pubVH, 2, pubTopic.length);

        out.write(buildPacket(0x30, pubVH.length + pubPayload.length, pubVH, pubPayload));
        out.flush();
        System.out.println("[TX] PUBLISH /store/data (self-test)");

        // Wait for messages
        for (int i = 0; i < 10; i++) {
            try {
                resp = readRaw(in);
                if (resp != null) {
                    System.out.println("[RX] type=0x" + String.format("%02X", resp[0]) + " hex=" + bytesToHex(resp));
                }
            } catch (SocketTimeoutException e) {
                System.out.println("[tick " + i + "s] no data");
            }
        }

        socket.close();
        System.out.println("=== Done ===");
    }

    static byte[] readRaw(InputStream in) throws IOException {
        int b = in.read();
        if (b < 0) return null;
        System.out.println("  [readRaw] first=0x" + String.format("%02X", b));

        int multiplier = 1;
        int rl = 0;
        int eb;
        int rlBytes = 0;
        do {
            eb = in.read();
            rlBytes++;
            System.out.println("  [readRaw] rl byte[" + rlBytes + "]=0x" + String.format("%02X", eb));
            rl += (eb & 0x7F) * multiplier;
            multiplier *= 128;
        } while ((eb & 0x80) != 0);

        System.out.println("  [readRaw] remainingLength=" + rl);
        byte[] data = new byte[rl];
        int totalRead = 0;
        while (totalRead < rl) {
            int n = in.read(data, totalRead, rl - totalRead);
            if (n < 0) break;
            totalRead += n;
        }

        byte[] result = new byte[1 + rlBytes + rl];
        result[0] = (byte) b;
        int idx = 1;
        int tmp = rl;
        byte[] tmpRL = new byte[4];
        int tmpLen = 0;
        do {
            int eb2 = tmp % 128;
            tmp /= 128;
            if (tmp > 0) eb2 |= 0x80;
            tmpRL[tmpLen++] = (byte) eb2;
        } while (tmp > 0);
        System.arraycopy(tmpRL, 0, result, 1, tmpLen);
        System.arraycopy(data, 0, result, 1 + tmpLen, rl);
        return result;
    }

    static byte[] buildPacket(int type, int rl, byte[] vh, byte[] pl) {
        ByteArrayOutputStream baos = new ByteArrayOutputStream();
        baos.write(type);
        do {
            int b = rl % 128;
            rl /= 128;
            if (rl > 0) b |= 0x80;
            baos.write(b);
        } while (rl > 0);
        baos.write(vh, 0, vh.length);
        baos.write(pl, 0, pl.length);
        return baos.toByteArray();
    }

    static String bytesToHex(byte[] bytes) {
        StringBuilder sb = new StringBuilder();
        for (byte b : bytes) sb.append(String.format("%02X ", b));
        return sb.toString().trim();
    }
}
