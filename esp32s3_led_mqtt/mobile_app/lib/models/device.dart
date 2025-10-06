class Device {
  final int id;
  final String name;
   String status;
  final String topic;

  Device({
    required this.id,
    required this.name,
    required this.status,
    required this.topic,
  });

  factory Device.fromJson(Map<String, dynamic> json) {
    return Device(
      id: json['id'],
      name: json['name'],
      status: json['status'],
      topic: json['topic'],
    );
  }
}
