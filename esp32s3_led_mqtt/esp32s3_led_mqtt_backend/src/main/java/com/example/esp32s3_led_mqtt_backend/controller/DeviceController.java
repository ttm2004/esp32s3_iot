package com.example.esp32s3_led_mqtt_backend.controller;

import java.util.List;
import java.util.Map;

import org.springframework.beans.factory.annotation.Autowired;
import org.springframework.integration.mqtt.support.MqttHeaders;
import org.springframework.messaging.Message;
import org.springframework.messaging.MessageChannel;
import org.springframework.messaging.support.MessageBuilder;
import org.springframework.web.bind.annotation.CrossOrigin;
import org.springframework.web.bind.annotation.DeleteMapping;
import org.springframework.web.bind.annotation.GetMapping;
import org.springframework.web.bind.annotation.PathVariable;
import org.springframework.web.bind.annotation.PostMapping;
import org.springframework.web.bind.annotation.PutMapping;
import org.springframework.web.bind.annotation.RequestBody;
import org.springframework.web.bind.annotation.RequestMapping;
import org.springframework.web.bind.annotation.RestController;

import com.example.esp32s3_led_mqtt_backend.model.Device;
import com.example.esp32s3_led_mqtt_backend.repository.DeviceRepository;

@RestController
@RequestMapping("/api/devices")
@CrossOrigin(origins = "*")
public class DeviceController {

    @Autowired
    private DeviceRepository repo;

    @Autowired
    private MessageChannel mqttOutboundChannel;

    // Lấy danh sách thiết bị
    @GetMapping
    public List<Device> getAll() {
        return repo.findAll();
    }

    // Đăng ký thiết bị mới
    @PostMapping
    public Device create(@RequestBody Device device) {
        return repo.save(device);
    }

    // Cập nhật thông tin thiết bị
    @PutMapping("/{id}")
    public Device update(@PathVariable Long id, @RequestBody Device newDevice) {
        Device device = repo.findById(id).orElseThrow();
        device.setName(newDevice.getName());
        device.setTopic(newDevice.getTopic());
        device.setStatus(newDevice.getStatus());
        return repo.save(device);
    }

    // Xóa thiết bị
    @DeleteMapping("/{id}")
    public String delete(@PathVariable Long id) {
        Device device = repo.findById(id).orElseThrow();
        repo.delete(device);
        return "Đã xóa thiết bị: " + device.getName();
    }

    // Điều khiển thiết bị
    @PostMapping("/{id}/control")
    public String control(@PathVariable Long id, @RequestBody Map<String, String> body) {
        String status = body.get("status");
        Device device = repo.findById(id).orElseThrow();

        String payload;

        // Nếu là motor thì cho phép cả SPEED
        if (device.getTopic().contains("motor")) {
            if ("ON".equalsIgnoreCase(status)) {
                device.setStatus("ON");
                payload = "ON";
            } else if ("OFF".equalsIgnoreCase(status)) {
                device.setStatus("OFF");
                payload = "OFF";
            } else if (status.toUpperCase().startsWith("SPEED:")) {
                device.setStatus(status.toUpperCase());
                payload = status.toUpperCase();
            } else {
                try {
                    int speed = Integer.parseInt(status);
                    if (speed >= 0 && speed <= 100) {
                        device.setStatus("SPEED:" + speed);
                        payload = "SPEED:" + speed;
                    } else {
                        return "Tốc độ không hợp lệ (0–100)";
                    }
                } catch (NumberFormatException e) {
                    return "Lệnh không hợp lệ cho motor! Dùng ON, OFF hoặc SPEED:x";
                }
            }
        }
        // Các thiết bị khác chỉ ON/OFF
        else {
            if ("ON".equalsIgnoreCase(status)) {
                device.setStatus("ON");
                payload = "ON";
            } else if ("OFF".equalsIgnoreCase(status)) {
                device.setStatus("OFF");
                payload = "OFF";
            } else {
                return "Lệnh không hợp lệ cho thiết bị này! Chỉ ON hoặc OFF.";
            }
        }

        // Lưu DB
        repo.save(device);

        // Publish MQTT
        Message<String> message = MessageBuilder.withPayload(payload)
                .setHeader(MqttHeaders.TOPIC, device.getTopic())
                .build();
        mqttOutboundChannel.send(message);

        return "Đã gửi lệnh [" + payload + "] đến thiết bị: " + device.getName();
    }

}
