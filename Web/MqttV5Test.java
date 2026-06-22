import java.io.*;
import java.net.*;
import java.nio.charset.StandardCharsets;

public class MqttV5Test {
    public static void main(String[] args) throws Exception {
        System.out.println("=== MQTT v5 Raw Test ===");
        Socket socket = new Socket("127.0.0.1", 1883);
        socket.setSoTimeout(3000);
        OutputStream out = socket.getOutputStream();
        InputStream in = socket.getInputStream();

        // CONNECT v5: type=0x10, propertyLength=0, clientId
        byte[] clientId = "V5RawTest".getBytes(StandardCharsets.UTF_8);
        // Remaining: propertyLength(1) + clientId length(2) + clientId
        int rl = 1 + 2 + clientId.length;
        ByteArrayOutputStream baos = new ByteArrayOutputStream();
        baos.write(0x10); // CONNECT
        writeRL(baos, rl);
        baos.write(0x04); // Protocol: "MQTT" (4 bytes)
        baos.write(0x00); baos.write(0x04); baos.write('M'); baos.write('Q'); baos.write('T'); baos.write('T');
        baos.write(0x05); // v5
        baos.write(0x02); // Clean Start
        baos.write(0x00); baos.write(0x3C); // Keep Alive 60s
        baos.write(0x00); // Property Length = 0
        baos.write(0x00); baos.write((byte)clientId.length); // Client ID length
        baos.write(clientId);
        out.write(baos.toByteArray()); out.flush();
        System.out.println("[TX] CONNECT v5");

        byte[] resp = readRaw(in);
        System.out.println("[RX] " + hex(resp));
        if (resp != null && resp[0] == 0x20) System.out.println("CONNACK rc=" + resp[3]);

        // SUBSCRIBE v5: type=0x82
        byte[] topic = "/store/data".getBytes(StandardCharsets.UTF_8);
        baos = new ByteArrayOutputStream();
        baos.write(0x82);
        int subRL = 2 + 1 + 2 + topic.length + 1; // packetId(2) + propertyLen(1) + topicLen(2) + topic + qos(1)
        writeRL(baos, subRL);
        baos.write(0x00); baos.write(0x01); // Packet ID = 1
        baos.write(0x00); // Property Length = 0
        baos.write(0x00); baos.write((byte)topic.length);
        baos.write(topic);
        baos.write(0x01); // QoS 1
        out.write(baos.toByteArray()); out.flush();
        System.out.println("[TX] SUBSCRIBE /store/data");

        resp = readRaw(in);
        System.out.println("[RX] " + hex(resp));
        if (resp != null && resp[0] == 0x90) System.out.println("SUBACK rc=" + resp[5]);

        System.out.println("Waiting for messages...");
        for (int i = 0; i < 15; i++) {
            try {
                byte[] p = readRaw(in);
                if (p != null) {
                    int type = (p[0] & 0xF0) >> 4;
                    System.out.println("[RX type=" + type + "] " + hex(p));
                    if (type == 3) {
                        // Parse v5 PUBLISH: fixed header + propLen + topicLen + topic + payload
                        int propLen = p[3] & 0xFF; // property length after remaining length byte
                        int idx = 4 + propLen; // skip properties
                        int tLen = ((p[idx] & 0xFF) << 8) | (p[idx+1] & 0xFF);
                        String t = new String(p, idx+2, tLen, StandardCharsets.UTF_8);
                        String m = new String(p, idx+2+tLen, p.length - idx-2-tLen, StandardCharsets.UTF_8);
                        System.out.println("  topic=" + t + " payload=" + m);
                    }
                }
            } catch (SocketTimeoutException e) {
                out.write(new byte[]{(byte)0xC0, 0x00}); out.flush();
                System.out.println("[tick " + i + "]");
            }
        }
        socket.close();
        System.out.println("=== Done ===");
    }

    static byte[] readRaw(InputStream in) throws IOException {
        int b = in.read(); if (b < 0) return null;
        int m = 1, rl = 0, eb;
        do { eb = in.read(); rl += (eb & 0x7F) * m; m *= 128; } while ((eb & 0x80) != 0);
        byte[] data = new byte[rl];
        int tr = 0; while (tr < rl) { int n = in.read(data, tr, rl - tr); if (n < 0) break; tr += n; }
        ByteArrayOutputStream bo = new ByteArrayOutputStream();
        bo.write(b);
        int tmp = rl; byte[] tb = new byte[4]; int tn = 0;
        do { int e = tmp % 128; tmp /= 128; if (tmp > 0) e |= 0x80; tb[tn++] = (byte) e; } while (tmp > 0);
        bo.write(tb, 0, tn); bo.write(data, 0, rl);
        return bo.toByteArray();
    }

    static void writeRL(OutputStream os, int rl) throws IOException {
        do { int e = rl % 128; rl /= 128; if (rl > 0) e |= 0x80; os.write(e); } while (rl > 0);
    }

    static String hex(byte[] b) {
        if (b == null) return "null";
        StringBuilder s = new StringBuilder();
        for (int i = 0; i < Math.min(b.length, 30); i++) s.append(String.format("%02X ", b[i]));
        return s.toString().trim();
    }
}
