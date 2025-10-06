package com.example.esp32s3_led_mqtt_backend.config;

import org.eclipse.paho.client.mqttv3.MqttConnectOptions;
import org.springframework.beans.factory.annotation.Autowired;
import org.springframework.beans.factory.annotation.Value;
import org.springframework.context.annotation.Bean;
import org.springframework.context.annotation.Configuration;
import org.springframework.integration.annotation.ServiceActivator;
import org.springframework.integration.channel.DirectChannel;
import org.springframework.integration.mqtt.core.DefaultMqttPahoClientFactory;
import org.springframework.integration.mqtt.core.MqttPahoClientFactory;
import org.springframework.integration.mqtt.inbound.MqttPahoMessageDrivenChannelAdapter;
import org.springframework.integration.mqtt.outbound.MqttPahoMessageHandler;
import org.springframework.messaging.MessageChannel;
import org.springframework.messaging.MessageHandler;

import com.example.esp32s3_led_mqtt_backend.repository.DeviceRepository;

@Configuration
public class MqttConfig {

    @Autowired
    private DeviceRepository repo;

    @Value("${mqtt.broker}")
    private String broker;

    @Value("${mqtt.clientId}")
    private String clientId;

    @Value("${mqtt.topic.status}")
    private String statusTopic;

    @Value("${mqtt.topic.control}")
    private String controlTopic;

    // ===== Factory MQTT Client =====
    @Bean
    public MqttPahoClientFactory mqttClientFactory() {
        DefaultMqttPahoClientFactory factory = new DefaultMqttPahoClientFactory();
        MqttConnectOptions options = new MqttConnectOptions();
        options.setServerURIs(new String[] { broker });
        options.setAutomaticReconnect(true);
        options.setCleanSession(true);
        factory.setConnectionOptions(options);
        return factory;
    }

    // ===== Channel nhận message từ ESP32 =====
    @Bean
    public MessageChannel mqttInputChannel() {
        return new DirectChannel();
    }

    // ===== Adapter subscribe topic trạng thái từ ESP32 =====
    @Bean
    public MqttPahoMessageDrivenChannelAdapter inbound() {
        // Sub cả control và status
        MqttPahoMessageDrivenChannelAdapter adapter = new MqttPahoMessageDrivenChannelAdapter(
                clientId + "-in",
                mqttClientFactory(),
                statusTopic, controlTopic);
        adapter.setQos(1); 
        adapter.setOutputChannel(mqttInputChannel());
        return adapter;
    }

    // ===== Subscriber xử lý message từ ESP32 =====
    @Bean
    @ServiceActivator(inputChannel = "mqttInputChannel")
    public MessageHandler mqttInbound(DeviceRepository repo) {
        return message -> {
            String payload = message.getPayload().toString().trim();
            String topic = message.getHeaders().get("mqtt_receivedTopic").toString();

            System.out.println("Nhận từ MQTT: " + payload + " (topic: " + topic + ")");

            // Tìm device theo topic
            repo.findAll().forEach(device -> {
                if (topic.equals(device.getTopic())) {
                    device.setStatus(payload.toUpperCase());
                    repo.saveAndFlush(device);
                    System.out.println("DB cập nhật: " + device.getName() + " = " + payload.toUpperCase());
                }
            });
        };
    }

    // ===== Channel publish ra MQTT (gửi lệnh điều khiển ESP) =====
    @Bean
    public MessageChannel mqttOutboundChannel() {
        return new DirectChannel();
    }

    @Bean
    @ServiceActivator(inputChannel = "mqttOutboundChannel")
    public MessageHandler mqttOutbound() {
        MqttPahoMessageHandler messageHandler = new MqttPahoMessageHandler(clientId + "-out", mqttClientFactory());
        messageHandler.setAsync(true);
        messageHandler.setDefaultTopic(controlTopic);
        return messageHandler;
    }
}
