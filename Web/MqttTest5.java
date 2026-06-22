import java.io.*;
import java.net.*;
import java.nio.charset.StandardCharsets;

public class MqttTest5 {
    public static void main(String[] args) throws Exception {
        System.out.println("=== MQTT Clean Test (no self-pub) ===");
        Socket socket = new Socket("127.0.0.1", 1883);
        socket.setSoTimeout(3000);
        OutputStream out = socket.getOutputStream();
        InputStream in = socket.getInputStream();

        // CONNECT
        byte[] varHeader = {0x00, 0x04, 'M', 'Q', 'T', 'T', 0x04, 0x02, 0x00, 0x3C};
        byte[] clientId = "CleanTest".getBytes(StandardCharsets.UTF_8);
        byte[] payload = new byte[2 + clientId.length];
        payload[1] = (byte) clientId.length;
        System.arraycopy(clientId, 0, payload, 2, clientId.length);
        out.write(buildPacket(0x10, varHeader.length + payload.length, varHeader, payload));
        out.flush();

        byte[] resp = readPacket(in);
        System.out.println("[1] CONNACK: " + (resp != null ? "rc=" + resp[3] : "null"));

        // SUBSCRIBE
        byte[] topic = "/store/data".getBytes(StandardCharsets.UTF_8);
        byte[] subVH = {0x00, 0x01};
        byte[] subPL = new byte[3 + topic.length];
        subPL[1] = (byte) topic.length;
        System.arraycopy(topic, 0, subPL, 2, topic.length);
        subPL[subPL.length - 1] = 0x01;
        out.write(buildPacket(0x82, subVH.length + subPL.length, subVH, subPL));
        out.flush();

        resp = readPacket(in);
        System.out.println("[2] SUBACK: " + (resp != null ? "rc=" + resp[4] : "null"));
        System.out.println("[3] Waiting for external messages... (publish from another terminal)");

        // Just wait and read
        for (int i = 0; i < 15; i++) {
            try {
                byte[] pkt = readPacket(in);
                if (pkt != null) {
                    int type = (pkt[0] & 0xF0) >> 4;
                    System.out.println("[RX #" + i + "] type=" + type + " hex=" + bytesToHex(pkt));
                    if (type == 3) {
                        int tLen = ((pkt[2] & 0xFF) << 8) | (pkt[3] & 0xFF);
                        String t = new String(pkt, 4, tLen, StandardCharsets.UTF_8);
                        String m = new String(pkt, 4 + tLen, pkt.length - 4 - tLen, StandardCharsets.UTF_8);
                        System.out.println("  topic=" + t + " payload=" + m);
                    }
                }
            } catch (SocketTimeoutException e) {
                // Send PINGREQ
                out.write(new byte[]{(byte) 0xC0, 0x00});
                out.flush();
                System.out.println("[tick " + i + "s] PINGREQ sent");
            }
        }
        socket.close();
        System.out.println("=== Done ===");
    }

    static byte[] readPacket(InputStream in) throws IOException {
        int b = in.read();
        if (b < 0) return null;
        int multiplier = 1, rl = 0, eb;
        do { eb = in.read(); rl += (eb & 0x7F) * multiplier; multiplier *= 128; } while ((eb & 0x80) != 0);
        byte[] data = new byte[rl];
        int totalRead = 0;
        while (totalRead < rl) { int n = in.read(data, totalRead, rl - totalRead); if (n < 0) break; totalRead += n; }
        byte[] result = new byte[1 + 4 + rl];
        result[0] = (byte) b;
        int idx = 1;
        int tmp = rl;
        byte[] tmpRL = new byte[4]; int tmpLen = 0;
        do { int eb2 = tmp % 128; tmp /= 128; if (tmp > 0) eb2 |= 0x80; tmpRL[tmpLen++] = (byte) eb2; } while (tmp > 0);
        System.arraycopy(tmpRL, 0, result, 1, tmpLen);
        System.arraycopy(data, 0, result, 1 + tmpLen, rl);
        byte[] finalResult = new byte[1 + tmpLen + rl];
        System.arraycopy(result, 0, finalResult, 0, finalResult.length);
        return finalResult;
    }

    static byte[] buildPacket(int type, int rl, byte[] vh, byte[] pl) {
        ByteArrayOutputStream baos = new ByteArrayOutputStream();
        baos.write(type);
        do { int b = rl % 128; rl /= 128; if (rl > 0) b |= 0x80; baos.write(b); } while (rl > 0);
        baos.write(vh, 0, vh.length); baos.write(pl, 0, pl.length);
        return baos.toByteArray();
    }

    static String bytesToHex(byte[] bytes) {
        StringBuilder sb = new StringBuilder();
        for (int i = 0; i < Math.min(bytes.length, 20); i++) sb.append(String.format("%02X ", bytes[i]));
        return sb.toString().trim();
    }
}
