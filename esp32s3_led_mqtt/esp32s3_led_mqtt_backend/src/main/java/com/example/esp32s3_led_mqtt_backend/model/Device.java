package com.example.esp32s3_led_mqtt_backend.model;

import jakarta.persistence.*;

@Entity
@Table(name = "devices")
public class Device {
    @Id
    @GeneratedValue(strategy = GenerationType.IDENTITY)
    private Long id;

    private String name;        // tên thiết bị
    private String status;      // trạng thái: ON / OFF
    private String topic;       // topic MQTT mà ESP32 subscribe

    public Device() {}
    public Device(String name, String status, String topic) {
        this.name = name;
        this.status = status;
        this.topic = topic;
    }

    // getters & setters
    public Long getId() { return id; }
    public void setId(Long id) { this.id = id; }
    public String getName() { return name; }
    public void setName(String name) { this.name = name; }
    public String getStatus() { return status; }
    public void setStatus(String status) { this.status = status; }
    public String getTopic() { return topic; }
    public void setTopic(String topic) { this.topic = topic; }
}
