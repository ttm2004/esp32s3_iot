import 'package:flutter/material.dart';
import '../models/device.dart';
import '../services/device_service.dart';

class DeviceDetailScreen extends StatefulWidget {
  final Device device;

  const DeviceDetailScreen({Key? key, required this.device}) : super(key: key);

  @override
  State<DeviceDetailScreen> createState() => _DeviceDetailScreenState();
}

class _DeviceDetailScreenState extends State<DeviceDetailScreen> {
  final DeviceService service = DeviceService();
  late TextEditingController nameCtrl;
  late TextEditingController topicCtrl;

  @override
  void initState() {
    super.initState();
    nameCtrl = TextEditingController(text: widget.device.name);
    topicCtrl = TextEditingController(text: widget.device.topic);
  }

  Future<void> _control(String status) async {
    await service.controlDevice(widget.device.id, status);
    ScaffoldMessenger.of(context).showSnackBar(
      SnackBar(content: Text("Đã gửi lệnh $status cho ${widget.device.name}")),
    );
    setState(() {
      widget.device.status = status;
    });
  }

  Future<void> _saveChanges() async {
    final updated = Device(
      id: widget.device.id,
      name: nameCtrl.text,
      status: widget.device.status,
      topic: topicCtrl.text,
    );
    await service.updateDevice(updated); // ✅ Gọi update, không gọi add
    ScaffoldMessenger.of(context).showSnackBar(
      const SnackBar(content: Text("Đã lưu thay đổi")),
    );
    Navigator.pop(context, true); // quay lại danh sách và refresh
  }

  @override
  Widget build(BuildContext context) {
    return Scaffold(
      appBar: AppBar(title: Text("Chi tiết: ${widget.device.name}")),
      body: Padding(
        padding: const EdgeInsets.all(16),
        child: Column(
          crossAxisAlignment: CrossAxisAlignment.start,
          children: [
            Text("ID: ${widget.device.id}", style: const TextStyle(fontSize: 16)),
            const SizedBox(height: 12),
            TextField(
              controller: nameCtrl,
              decoration: const InputDecoration(labelText: "Tên thiết bị"),
            ),
            const SizedBox(height: 12),
            TextField(
              controller: topicCtrl,
              decoration: const InputDecoration(labelText: "MQTT Topic"),
            ),
            const SizedBox(height: 20),
            Text("Trạng thái hiện tại: ${widget.device.status}", style: const TextStyle(fontSize: 16)),
            const SizedBox(height: 20),
            Row(
              children: [
                ElevatedButton(
                  onPressed: () => _control("ON"),
                  child: const Text("BẬT"),
                ),
                const SizedBox(width: 12),
                ElevatedButton(
                  style: ElevatedButton.styleFrom(backgroundColor: Colors.red),
                  onPressed: () => _control("OFF"),
                  child: const Text("TẮT"),
                ),
              ],
            ),
            const SizedBox(height: 30),
            Center(
              child: ElevatedButton.icon(
                icon: const Icon(Icons.save),
                label: const Text("Lưu thay đổi"),
                onPressed: _saveChanges,
              ),
            )
          ],
        ),
      ),
    );
  }
}
