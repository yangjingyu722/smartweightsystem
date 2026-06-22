import java.io.*;
import java.net.*;
import java.nio.charset.StandardCharsets;

public class MqttV5Test2 {
    public static void main(String[] args) throws Exception {
        System.out.println("=== MQTT v5 Raw Test v2 ===");
        Socket socket = new Socket("127.0.0.1", 1883);
        socket.setSoTimeout(3000);
        OutputStream out = socket.getOutputStream();
        InputStream in = socket.getInputStream();

        // CONNECT v5
        byte[] clientId = "V5Test2".getBytes(StandardCharsets.UTF_8);
        ByteArrayOutputStream vh = new ByteArrayOutputStream();
        // Protocol Name
        vh.write(0x00); vh.write(0x04); vh.write('M'); vh.write('Q'); vh.write('T'); vh.write('T');
        // Protocol Level = 5
        vh.write(0x05);
        // Connect Flags = 0x02 (Clean Start)
        vh.write(0x02);
        // Keep Alive = 60s
        vh.write(0x00); vh.write(0x3C);
        // Connect Properties: Property Length = 0
        vh.write(0x00);

        // Payload: Client ID
        byte[] pl = new byte[2 + clientId.length];
        pl[0] = 0x00; pl[1] = (byte) clientId.length;
        System.arraycopy(clientId, 0, pl, 2, clientId.length);

        byte[] pkt = makePacket(0x10, vh.toByteArray(), pl);
        out.write(pkt); out.flush();
        System.out.println("[TX] CONNECT v5, packet=" + pkt.length + " bytes");

        byte[] resp = readRaw(in);
        System.out.println("[RX] " + hex(resp));
        if (resp != null && resp[0] == 0x20) System.out.println("  CONNACK rc=" + resp[3]);

        // SUBSCRIBE v5
        byte[] topic = "/store/data".getBytes(StandardCharsets.UTF_8);
        ByteArrayOutputStream subVH = new ByteArrayOutputStream();
        subVH.write(0x00); subVH.write(0x01); // Packet ID = 1
        subVH.write(0x00); // Subscription Properties Length = 0

        byte[] subPL = new byte[2 + topic.length + 1];
        subPL[0] = 0x00; subPL[1] = (byte) topic.length;
        System.arraycopy(topic, 0, subPL, 2, topic.length);
        subPL[subPL.length - 1] = 0x01; // QoS 1

        pkt = makePacket(0x82, subVH.toByteArray(), subPL);
        out.write(pkt); out.flush();
        System.out.println("[TX] SUBSCRIBE /store/data");

        resp = readRaw(in);
        System.out.println("[RX] " + hex(resp));

        System.out.println("Waiting for messages...");
        for (int i = 0; i < 15; i++) {
            try {
                byte[] p = readRaw(in);
                if (p != null) {
                    int type = (p[0] & 0xF0) >> 4;
                    System.out.println("[RX type=" + type + "] " + hex(p));
                    if (type == 3) {
                        System.out.println("  payload=" + new String(p, Math.min(p.length, 10), p.length - Math.min(p.length, 10), StandardCharsets.UTF_8));
                    }
                }
            } catch (SocketTimeoutException e) {
                out.write(new byte[]{(byte)0xC0, 0x00}); out.flush();
                System.out.println("[tick " + i + "]");
            }
        }
        socket.close();
    }

    static byte[] makePacket(int type, byte[] vh, byte[] pl) {
        int rl = vh.length + pl.length;
        ByteArrayOutputStream bo = new ByteArrayOutputStream();
        bo.write(type);
        // Variable-length encoding
        do { int e = rl % 128; rl /= 128; if (rl > 0) e |= 0x80; bo.write(e); } while (rl > 0);
        bo.write(vh, 0, vh.length);
        bo.write(pl, 0, pl.length);
        return bo.toByteArray();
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

    static String hex(byte[] b) {
        if (b == null) return "null";
        StringBuilder s = new StringBuilder();
        for (int i = 0; i < Math.min(b.length, 30); i++) s.append(String.format("%02X ", b[i]));
        return s.toString().trim();
    }
}
