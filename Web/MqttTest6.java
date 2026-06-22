import java.io.*;
import java.net.*;
import java.nio.charset.StandardCharsets;

public class MqttTest6 {
    public static void main(String[] args) throws Exception {
        System.out.println("=== QoS 0 Test ===");
        Socket socket = new Socket("127.0.0.1", 1883);
        socket.setSoTimeout(3000);
        OutputStream out = socket.getOutputStream();
        InputStream in = socket.getInputStream();

        // CONNECT
        byte[] vh = {0x00,0x04,'M','Q','T','T',0x04,0x02,0x00,0x3C};
        byte[] cid = "QoS0Test".getBytes(StandardCharsets.UTF_8);
        byte[] pl = new byte[2+cid.length]; pl[1]=(byte)cid.length;
        System.arraycopy(cid,0,pl,2,cid.length);
        out.write(bldPkt(0x10,vh.length+pl.length,vh,pl)); out.flush();
        byte[] r = rdPkt(in); System.out.println("CONNACK rc="+r[3]);

        // SUBSCRIBE QoS 0
        byte[] topic = "/store/data".getBytes(StandardCharsets.UTF_8);
        byte[] sVH = {0x00,0x01};
        byte[] sPL = new byte[3+topic.length]; sPL[1]=(byte)topic.length;
        System.arraycopy(topic,0,sPL,2,topic.length); sPL[sPL.length-1]=0x00; // QoS 0!
        out.write(bldPkt(0x82,sVH.length+sPL.length,sVH,sPL)); out.flush();
        r = rdPkt(in); System.out.println("SUBACK rc="+r[4]);

        System.out.println("Waiting...");
        for (int i=0;i<15;i++) {
            try {
                byte[] p = rdPkt(in);
                if (p!=null) {
                    int t=(p[0]&0xF0)>>4;
                    System.out.println("RX type="+t+" "+hex(p));
                    if (t==3) {
                        int tl=((p[2]&0xFF)<<8)|(p[3]&0xFF);
                        System.out.println("  topic="+new String(p,4,tl,StandardCharsets.UTF_8)+" payload="+new String(p,4+tl,p.length-4-tl,StandardCharsets.UTF_8));
                    }
                }
            } catch (SocketTimeoutException e) {
                out.write(new byte[]{(byte)0xC0,0x00}); out.flush();
                System.out.println("tick "+i);
            }
        }
        socket.close();
    }
    static byte[] bldPkt(int t,int rl,byte[] vh,byte[] pl) {
        ByteArrayOutputStream b=new ByteArrayOutputStream(); b.write(t);
        do{int e=rl%128;rl/=128;if(rl>0)e|=0x80;b.write(e);}while(rl>0);
        b.write(vh,0,vh.length);b.write(pl,0,pl.length);return b.toByteArray();
    }
    static byte[] rdPkt(InputStream in) throws IOException {
        int b=in.read();if(b<0)return null;
        int m=1,rl=0,eb;do{eb=in.read();rl+=(eb&0x7F)*m;m*=128;}while((eb&0x80)!=0);
        byte[]d=new byte[rl];int tr=0;while(tr<rl){int n=in.read(d,tr,rl-tr);if(n<0)break;tr+=n;}
        ByteArrayOutputStream bo=new ByteArrayOutputStream();bo.write(b);
        int tmp=rl;byte[]tb=new byte[4];int tn=0;
        do{int e=tmp%128;tmp/=128;if(tmp>0)e|=0x80;tb[tn++]=(byte)e;}while(tmp>0);
        bo.write(tb,0,tn);bo.write(d,0,rl);return bo.toByteArray();
    }
    static String hex(byte[]b){StringBuilder s=new StringBuilder();for(int i=0;i<Math.min(b.length,30);i++)s.append(String.format("%02X ",b[i]));return s.toString().trim();}
}
