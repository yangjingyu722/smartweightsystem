import java.io.*;
import java.net.*;
import java.nio.charset.StandardCharsets;
public class MqttJavaPub {
    public static void main(String[] args) throws Exception {
        Socket s = new Socket("127.0.0.1", 1883);
        OutputStream o = s.getOutputStream(); InputStream i = s.getInputStream();
        // CONNECT v3.1.1
        byte[] vh = {0x00,0x04,'M','Q','T','T',0x04,0x02,0x00,0x3C};
        byte[] cid = "JavaPub".getBytes(StandardCharsets.UTF_8);
        byte[] pl = new byte[2+cid.length]; pl[1]=(byte)cid.length; System.arraycopy(cid,0,pl,2,cid.length);
        o.write(bldPkt(0x10,vh.length+pl.length,vh,pl)); o.flush();
        byte[] r = rdPkt(i); System.out.println("CONNACK");
        // PUBLISH /store/data QoS 0
        byte[] topic = "/store/data".getBytes(StandardCharsets.UTF_8);
        byte[] pubVH = new byte[2+topic.length];
        pubVH[0]=(byte)((topic.length>>8)&0xFF); pubVH[1]=(byte)(topic.length&0xFF);
        System.arraycopy(topic,0,pubVH,2,topic.length);
        byte[] pubPL = "{\"test\":\"java_pub_to_java_sub\"}".getBytes(StandardCharsets.UTF_8);
        o.write(bldPkt(0x30,pubVH.length+pubPL.length,pubVH,pubPL)); o.flush();
        System.out.println("Published!");
        Thread.sleep(2000); s.close();
    }
    static byte[] bldPkt(int t,int rl,byte[] vh,byte[] pl){ByteArrayOutputStream b=new ByteArrayOutputStream();b.write(t);do{int e=rl%128;rl/=128;if(rl>0)e|=0x80;b.write(e);}while(rl>0);b.write(vh,0,vh.length);b.write(pl,0,pl.length);return b.toByteArray();}
    static byte[] rdPkt(InputStream in)throws IOException{int b=in.read();if(b<0)return null;int m=1,rl=0,eb;do{eb=in.read();rl+=(eb&0x7F)*m;m*=128;}while((eb&0x80)!=0);byte[]d=new byte[rl];int tr=0;while(tr<rl){int n=in.read(d,tr,rl-tr);if(n<0)break;tr+=n;}ByteArrayOutputStream bo=new ByteArrayOutputStream();bo.write(b);int tmp=rl;byte[]tb=new byte[4];int tn=0;do{int e=tmp%128;tmp/=128;if(tmp>0)e|=0x80;tb[tn++]=(byte)e;}while(tmp>0);bo.write(tb,0,tn);bo.write(d,0,rl);return bo.toByteArray();}
}
