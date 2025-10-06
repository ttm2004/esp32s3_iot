import 'package:flutter/material.dart';
import '../services/device_service.dart';
import '../models/device.dart';
import 'device_detail_screen.dart';

class DeviceListScreen extends StatefulWidget {
  const DeviceListScreen({Key? key}) : super(key: key);

  @override
  State<DeviceListScreen> createState() => _DeviceListScreenState();
}

class _DeviceListScreenState extends State<DeviceListScreen> {
  final DeviceService service = DeviceService();
  late Future<List<Device>> devices;

  @override
  void initState() {
    super.initState();
    devices = service.getDevices();
  }

  void _refresh() {
    setState(() {
      devices = service.getDevices();
    });
  }

  void _addDeviceDialog() {
    final nameCtrl = TextEditingController();
    final topicCtrl = TextEditingController();

    showDialog(
      context: context,
      builder: (_) => AlertDialog(
        title: const Text("Thêm thiết bị"),
        content: Column(
          mainAxisSize: MainAxisSize.min,
          children: [
            TextField(controller: nameCtrl, decoration: const InputDecoration(labelText: "Tên thiết bị")),
            TextField(controller: topicCtrl, decoration: const InputDecoration(labelText: "MQTT Topic")),
          ],
        ),
        actions: [
          TextButton(onPressed: () => Navigator.pop(context), child: const Text("Hủy")),
          ElevatedButton(
            child: const Text("Thêm"),
            onPressed: () async {
              final newDevice = Device(id: 0, name: nameCtrl.text, status: "OFF", topic: topicCtrl.text);
              await service.addDevice(newDevice);
              Navigator.pop(context);
              _refresh();
            },
          ),
        ],
      ),
    );
  }

  void _deleteDevice(Device device) {
    showDialog(
      context: context,
      builder: (_) => AlertDialog(
        title: const Text("Xác nhận xóa"),
        content: Text("Bạn có chắc muốn xóa '${device.name}' không?"),
        actions: [
          TextButton(onPressed: () => Navigator.pop(context), child: const Text("Hủy")),
          ElevatedButton(
            style: ElevatedButton.styleFrom(backgroundColor: Colors.red),
            child: const Text("Xóa"),
            onPressed: () async {
              await service.deleteDevice(device.id);
              Navigator.pop(context);
              _refresh();
            },
          ),
        ],
      ),
    );
  }

  void _controlDevice(int id, String status) async {
    await service.controlDevice(id, status);
    _refresh();
  }

  @override
  Widget build(BuildContext context) {
    return Scaffold(
      appBar: AppBar(title: const Text("ESP32S3 IoT Devices")),
      body: FutureBuilder<List<Device>>(
        future: devices,
        builder: (context, snapshot) {
          if (snapshot.hasData) {
            return ListView(
              children: snapshot.data!.map((device) {
                return Card(
                  child: ListTile(
                    leading: Icon(Icons.memory, color: device.status == "ON" ? Colors.green : Colors.red),
                    title: Text(device.name),
                    subtitle: Text("Trạng thái: ${device.status}"),
                    onTap: () async {
                      await Navigator.push(
                        context,
                        MaterialPageRoute(builder: (_) => DeviceDetailScreen(device: device)),
                      );
                      _refresh();
                    },
                    trailing: Row(
                      mainAxisSize: MainAxisSize.min,
                      children: [
                        IconButton(
                          icon: const Icon(Icons.power_settings_new, color: Colors.green),
                          onPressed: () => _controlDevice(device.id, "ON"),
                        ),
                        IconButton(
                          icon: const Icon(Icons.power_off, color: Colors.red),
                          onPressed: () => _controlDevice(device.id, "OFF"),
                        ),
                        IconButton(
                          icon: const Icon(Icons.delete, color: Colors.red),
                          onPressed: () => _deleteDevice(device),
                        ),
                      ],
                    ),
                  ),
                );
              }).toList(),
            );
          } else if (snapshot.hasError) {
            return Center(child: Text("Lỗi: ${snapshot.error}"));
          }
          return const Center(child: CircularProgressIndicator());
        },
      ),
      floatingActionButton: FloatingActionButton(
        onPressed: _addDeviceDialog,
        child: const Icon(Icons.add),
      ),
    );
  }
}
