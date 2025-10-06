import 'dart:convert';
import 'package:http/http.dart' as http;
import '../models/device.dart';


const String baseUrl = "http://192.168.1.29:8080/api/devices";

class DeviceService {
  Future<List<Device>> getDevices() async {
    final response = await http.get(Uri.parse(baseUrl));
    if (response.statusCode == 200) {
      List jsonResponse = json.decode(response.body);
      return jsonResponse.map((d) => Device.fromJson(d)).toList();
    } else {
      throw Exception("Không lấy được danh sách thiết bị");
    }
  }

  Future<Device> addDevice(Device device) async {
    final response = await http.post(
      Uri.parse(baseUrl),
      headers: {"Content-Type": "application/json"},
      body: json.encode({
        "name": device.name,
        "status": device.status,
        "topic": device.topic,
      }),
    );
    if (response.statusCode == 200 || response.statusCode == 201) {
      return Device.fromJson(json.decode(response.body));
    } else {
      throw Exception("Không thêm được thiết bị");
    }
  }

  
  Future<Device> updateDevice(Device device) async {
    final response = await http.put(
      Uri.parse("$baseUrl/${device.id}"),
      headers: {"Content-Type": "application/json"},
      body: json.encode({
        "name": device.name,
        "status": device.status,
        "topic": device.topic,
      }),
    );
    if (response.statusCode == 200) {
      return Device.fromJson(json.decode(response.body));
    } else {
      throw Exception("Không cập nhật được thiết bị");
    }
  }

  Future<void> deleteDevice(int id) async {
    final response = await http.delete(Uri.parse("$baseUrl/$id"));
    if (response.statusCode != 200) {
      throw Exception("Không xóa được thiết bị");
    }
  }

  Future<String> controlDevice(int id, String status) async {
    final response = await http.post(
      Uri.parse("$baseUrl/$id/control"),
      headers: {"Content-Type": "application/json"},
      body: json.encode({"status": status}),
    );
    if (response.statusCode == 200) {
      return response.body;
    } else {
      throw Exception("Không điều khiển được thiết bị");
    }
  }
}
