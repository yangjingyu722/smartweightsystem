import org.eclipse.paho.client.mqttv3.*;
import org.eclipse.paho.client.mqttv3.persist.MemoryPersistence;

public class MqttTest2 {
    static int msgCount = 0;

    public static void main(String[] args) throws Exception {
        System.out.println("=== MQTT Test v2 ===");
        String broker = "tcp://127.0.0.1:1883";
        String clientId = "Test-" + System.currentTimeMillis();

        MqttClient client = new MqttClient(broker, clientId, new MemoryPersistence());

        client.setCallback(new MqttCallback() {
            @Override
            public void connectionLost(Throwable cause) {
                System.out.println("[LOSS] Connection lost: " + cause.getMessage());
                cause.printStackTrace();
            }
            @Override
            public void messageArrived(String topic, MqttMessage message) {
                msgCount++;
                System.out.println("[MSG #" + msgCount + "] topic=" + topic + " payload=" + new String(message.getPayload()));
            }
            @Override
            public void deliveryComplete(IMqttDeliveryToken token) {}
        });

        MqttConnectOptions opts = new MqttConnectOptions();
        opts.setCleanSession(true);
        opts.setConnectionTimeout(10);
        opts.setKeepAliveInterval(30);

        System.out.println("[1] Connecting to " + broker);
        client.connect(opts);
        System.out.println("[2] Connected=" + client.isConnected());

        Thread.sleep(500);

        System.out.println("[3] Subscribing to /store/data");
        client.subscribe("/store/data", 1);
        System.out.println("[4] Subscribed. Waiting 30s for messages...");

        for (int i = 0; i < 30; i++) {
            Thread.sleep(1000);
            if (i % 5 == 0) System.out.println("[tick " + i + "s] msgs received=" + msgCount);
        }

        System.out.println("[5] Total messages received: " + msgCount);
        client.disconnect();
    }
}
