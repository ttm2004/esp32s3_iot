package com.example.esp32s3_led_mqtt_backend.repository;

import com.example.esp32s3_led_mqtt_backend.model.Device;
import org.springframework.data.jpa.repository.JpaRepository;

import java.util.Optional;

public interface DeviceRepository extends JpaRepository<Device, Long> {
    // 🔑 Thêm hàm này để tìm device theo topic MQTT
    Optional<Device> findByTopic(String topic);
}
