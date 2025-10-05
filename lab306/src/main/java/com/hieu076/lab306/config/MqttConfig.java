package com.hieu076.lab306.config;

import com.hieu076.lab306.model.Device;
import com.hieu076.lab306.model.Telemetry;
import com.hieu076.lab306.repository.DeviceRepository;
import com.hieu076.lab306.repository.TelemetryRepository;
import org.eclipse.paho.client.mqttv3.MqttConnectOptions;
import org.springframework.beans.factory.annotation.Autowired;
import org.springframework.context.annotation.Bean;
import org.springframework.context.annotation.Configuration;
import org.springframework.integration.annotation.ServiceActivator;
import org.springframework.integration.channel.DirectChannel;
import org.springframework.integration.mqtt.core.DefaultMqttPahoClientFactory;
import org.springframework.integration.mqtt.core.MqttPahoClientFactory;
import org.springframework.integration.mqtt.inbound.MqttPahoMessageDrivenChannelAdapter;
import org.springframework.integration.mqtt.outbound.MqttPahoMessageHandler;
import org.springframework.integration.mqtt.support.DefaultPahoMessageConverter;
import org.springframework.messaging.MessageChannel;
import org.springframework.messaging.MessageHandler;

@Configuration
public class MqttConfig {

    private final String brokerUrl = "tcp://localhost:1883";
    private final String clientId = "spring-boot-client";

    @Autowired
    private TelemetryRepository telemetryRepository;

    @Autowired
    private DeviceRepository deviceRepository;

    // Cấu hình MQTT Client Factory
    @Bean
    public MqttPahoClientFactory mqttClientFactory() {
        DefaultMqttPahoClientFactory factory = new DefaultMqttPahoClientFactory();
        MqttConnectOptions options = new MqttConnectOptions();
        options.setServerURIs(new String[]{brokerUrl});
        factory.setConnectionOptions(options);
        return factory;
    }

    // Kênh nhận message
    @Bean
    public MessageChannel mqttInputChannel() {
        return new DirectChannel();
    }

    // Adapter nhận message từ MQTT Broker
    @Bean
    public MqttPahoMessageDrivenChannelAdapter inbound() {
        // Subscribe tất cả topic (#)
        MqttPahoMessageDrivenChannelAdapter adapter =
                new MqttPahoMessageDrivenChannelAdapter(clientId + "_in",
                        mqttClientFactory(), "#"); // lắng nghe toàn bộ topic

        adapter.setCompletionTimeout(5000);
        adapter.setConverter(new DefaultPahoMessageConverter());
        adapter.setQos(1);
        adapter.setOutputChannel(mqttInputChannel());
        return adapter;
    }

    // Xử lý message nhận được
    @Bean
    @ServiceActivator(inputChannel = "mqttInputChannel")
    public MessageHandler handler() {
        return message -> {
            String topic = (String) message.getHeaders().get("mqtt_receivedTopic");
            String payload = message.getPayload().toString();

            System.out.println("📥 Received MQTT message:");
            System.out.println("   Topic: " + topic);
            System.out.println("   Payload: " + payload);

            // Tìm device theo topic
            Device device = deviceRepository.findByTopic(topic);

            Long deviceId = (device != null) ? device.getId() : 1L;
            if (device == null) {
                System.out.println("⚠️ Không tìm thấy thiết bị cho topic: " + topic);
            }

            // Kiểm tra duplicate trước khi lưu
            boolean exists = telemetryRepository.existsByDeviceIdAndPayload(deviceId, payload);
            if (!exists) {
                Telemetry telemetry = new Telemetry();
                telemetry.setDeviceId(deviceId);
                telemetry.setPayload(payload);
                telemetryRepository.save(telemetry);
                System.out.println("✅ Telemetry saved");
            } else {
                System.out.println("⚠️ Duplicate telemetry ignored");
            }
        };
    }

    // Kênh xuất message (publish)
    @Bean
    public MessageChannel mqttOutboundChannel() {
        return new DirectChannel();
    }

    // Publish MQTT
    @Bean
    @ServiceActivator(inputChannel = "mqttOutboundChannel")
    public MessageHandler mqttOutbound() {
        MqttPahoMessageHandler messageHandler =
                new MqttPahoMessageHandler(clientId + "_out", mqttClientFactory());
        messageHandler.setAsync(true);
        messageHandler.setDefaultTopic("/test/topic");
        return messageHandler;
    }
}
