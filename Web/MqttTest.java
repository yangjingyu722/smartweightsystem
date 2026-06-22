import org.eclipse.paho.client.mqttv3.*;
import org.eclipse.paho.client.mqttv3.persist.MemoryPersistence;

public class MqttTest {
    public static void main(String[] args) throws Exception {
        System.out.println("=== MQTT Test ===");
        String broker = "tcp://127.0.0.1:1883";
        String clientId = "TestClient-" + System.currentTimeMillis();
        String[] topics = {"/store/data", "/store/alarm", "/store/environment"};

        MqttClient client = new MqttClient(broker, clientId, new MemoryPersistence());

        client.setCallback(new MqttCallback() {
            @Override
            public void connectionLost(Throwable cause) {
                System.out.println("[LOSS] " + cause.getMessage());
            }
            @Override
            public void messageArrived(String topic, MqttMessage message) {
                System.out.println("[MSG] >>>>>> topic=" + topic);
                System.out.println("[MSG] payload=" + new String(message.getPayload()));
            }
            @Override
            public void deliveryComplete(IMqttDeliveryToken token) {}
        });

        MqttConnectOptions options = new MqttConnectOptions();
        options.setCleanSession(true);

        System.out.println("Connecting...");
        client.connect(options);
        System.out.println("Connected: " + client.isConnected());

        System.out.println("Subscribing...");
        client.subscribe(topics, new int[]{1, 1, 1});
        System.out.println("Subscribed. Waiting for messages... (60s)");

        Thread.sleep(60000);
        client.disconnect();
    }
}
