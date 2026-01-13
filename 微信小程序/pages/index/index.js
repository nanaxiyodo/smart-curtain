// index.js 完整修复版
Page({
  data: {
    // 连接状态
    isConnected: false,
    isConnecting: false,
    socketTask: null,
    
    // 环境数据（整数显示）
    temperature: '-- °C',
    humidity: '-- %',
    light: '---- lux',
    
    // 系统状态
    systemStatus: '未连接',
    statusColor: '#64748b', // 深灰色
    
    // 设备状态（仅本地显示用，无需设备反馈）
    isWatering: false,
    lightStatus: false,    // 灯光状态
    fanStatus: false,      // 风扇状态
    motorLeftStatus: false, // 电机左转状态
    motorRightStatus: false, // 电机右转状态
    
    // 模式控制（新增）
    autoMode: true,        // 默认自动模式
    autoControlStatus: '自动模式',
    
    // MQTT主题配置
    mqttTopics: {
      envData: 'stm32/sensor_data',
      deviceControl: 'smart_home/control'
    },
    // 警报相关
    activeAlerts: [],
    temperatureAlert: false,
    humidityAlert: false,
    lightAlert: false,
    
    // 连接参数
    serverUrl: 'wss://broker.emqx.io:8084/mqtt',
    reconnectCount: 0,
    maxReconnect: 3,
    
    // 阈值设置（整数）
    thresholds: {
      tempHigh: 30,
      tempLow: 10,
      humHigh: 80,
      humLow: 30,
      lightHigh: 1000,
      lightLow: 100
    },
    
    // 最大值设置
    maxValues: {
      temp: 50,
      hum: 100,
      light: 2000
    },
    
    // MQTT主题配置
    mqttTopics: {
      envData: 'stm32/sensor_data',
      deviceControl: 'smart_home/control'
    },
    
    // 系统日志
    logs: []
  },

  onLoad() {
    // 适配3.12.1，屏蔽WeixinJSBridge报错
    if (typeof wx !== 'undefined' && !wx.WeixinJSBridge) {
      wx.WeixinJSBridge = {};
    }
    this.addLog('系统就绪，点击"连接设备"开始监测');
  },

  // 添加日志记录
  addLog(content, isWarning = false) {
    const timestamp = new Date().toLocaleTimeString();
    const newLog = {
      id: Date.now(),
      time: timestamp,
      content: content,
      isWarning: isWarning
    };
    const updatedLogs = [newLog, ...this.data.logs].slice(0, 20);
    this.setData({ logs: updatedLogs });
  },

  // 模式切换功能（新增）
// index.js （仅展示修改的关键部分，其他代码保持不变）

// 模式切换功能（修改：发送JSON格式命令）
toggleAutoMode() {
  const newMode = !this.data.autoMode;
  this.setData({ 
    autoMode: newMode,
    autoControlStatus: newMode ? '自动模式' : '手动模式'
  });
  
  if (newMode) {
    this.addLog('🔧 切换到自动模式');
    // 改为发送JSON格式命令，不再用sendRawCommand
    this.sendDeviceCommand('mode', 'auto');
  } else {
    this.addLog('👋 切换到手动模式');
    // 改为发送JSON格式命令，不再用sendRawCommand
    this.sendDeviceCommand('mode', 'manual');
  }
},

// 设备控制函数（保持不变，已有JSON格式发送逻辑）
sendDeviceCommand(deviceType, command) {
  if (!this.data.isConnected || !this.data.socketTask) {
    this.addLog('请先连接设备', true);
    return false;
  }

  // JSON格式控制数据（已有的正确格式）
  const controlData = {
    device: deviceType,
    command: command,
    timestamp: Date.now()
  };
  
  const message = JSON.stringify(controlData);
  const topic = this.data.mqttTopics.deviceControl;
  
  // 发送MQTT PUBLISH报文（保持原有实现）
  const topicBytes = new TextEncoder().encode(topic);
  const topicLength = topicBytes.length;
  const messageBytes = new TextEncoder().encode(message);
  const messageLength = messageBytes.length;

  const remainingLength = 2 + topicLength + messageLength;
  const buffer = new Uint8Array(2 + remainingLength);
  let index = 0;

  buffer[index++] = 0x30;  // PUBLISH报文类型
  buffer[index++] = remainingLength;
  buffer[index++] = (topicLength >> 8) & 0xff;
  buffer[index++] = topicLength & 0xff;
  for (let i = 0; i < topicLength; i++) {
    buffer[index++] = topicBytes[i];
  }
  for (let i = 0; i < messageLength; i++) {
    buffer[index++] = messageBytes[i];
  }

  this.data.socketTask.send({
    data: buffer.buffer,
    success: () => {
      this.addLog(`已发送${deviceType}控制指令: ${command}`);
      return true;
    },
    fail: (err) => {
      this.addLog(`发送指令失败: ${err.errMsg}`, true);
      return false;
    }
  });
},

// 可以删除原有的sendRawCommand函数（如果不再使用）
// sendRawCommand(rawCommand) { ... }

  // 阈值设置函数（保持不变）
  onTempLowInput(e) {
    const value = parseInt(e.detail.value) || 0;
    if (value >= 0 && value < this.data.thresholds.tempHigh) {
      const updatedThresholds = { ...this.data.thresholds, tempLow: value };
      this.setData({ thresholds: updatedThresholds });
      this.addLog(`温度下限已更新: ${value}°C`);
      this.recheckTempAlert();
    }
  },

  onTempHighInput(e) {
    const value = parseInt(e.detail.value) || 0;
    if (value <= this.data.maxValues.temp && value > this.data.thresholds.tempLow) {
      const updatedThresholds = { ...this.data.thresholds, tempHigh: value };
      this.setData({ thresholds: updatedThresholds });
      this.addLog(`温度上限已更新: ${value}°C`);
      this.recheckTempAlert();
    }
  },

  onHumLowInput(e) {
    const value = parseInt(e.detail.value) || 0;
    if (value >= 0 && value < this.data.thresholds.humHigh) {
      const updatedThresholds = { ...this.data.thresholds, humLow: value };
      this.setData({ thresholds: updatedThresholds });
      this.addLog(`湿度下限已更新: ${value}%`);
      this.recheckHumAlert();
    }
  },

  onHumHighInput(e) {
    const value = parseInt(e.detail.value) || 0;
    if (value <= this.data.maxValues.hum && value > this.data.thresholds.humLow) {
      const updatedThresholds = { ...this.data.thresholds, humHigh: value };
      this.setData({ thresholds: updatedThresholds });
      this.addLog(`湿度上限已更新: ${value}%`);
      this.recheckHumAlert();
    }
  },

  onLightLowInput(e) {
    const value = parseInt(e.detail.value) || 0;
    if (value >= 0 && value < this.data.thresholds.lightHigh) {
      const updatedThresholds = { ...this.data.thresholds, lightLow: value };
      this.setData({ thresholds: updatedThresholds });
      this.addLog(`光照下限已更新: ${value}lux`);
      this.recheckLightAlert();
    }
  },

  onLightHighInput(e) {
    const value = parseInt(e.detail.value) || 0;
    if (value <= this.data.maxValues.light && value > this.data.thresholds.lightLow) {
      const updatedThresholds = { ...this.data.thresholds, lightHigh: value };
      this.setData({ thresholds: updatedThresholds });
      this.addLog(`光照上限已更新: ${value}lux`);
      this.recheckLightAlert();
    }
  },

  // 最大值设置
  onMaxTempInput(e) {
    const value = parseInt(e.detail.value) || 50;
    if (value > 0) {
      this.setData({ maxValues: { ...this.data.maxValues, temp: value } });
      this.addLog(`温度最大值已设置为: ${value}°C`);
    }
  },

  onMaxHumInput(e) {
    const value = parseInt(e.detail.value) || 100;
    if (value > 0) {
      this.setData({ maxValues: { ...this.data.maxValues, hum: value } });
      this.addLog(`湿度最大值已设置为: ${value}%`);
    }
  },

  onMaxLightInput(e) {
    const value = parseInt(e.detail.value) || 2000;
    if (value > 0) {
      this.setData({ maxValues: { ...this.data.maxValues, light: value } });
      this.addLog(`光照最大值已设置为: ${value}lux`);
    }
  },

  // 警报检查函数
  recheckTempAlert() {
    const tempMatch = this.data.temperature.match(/(\d+)/);
    if (tempMatch) {
      const currentTemp = parseInt(tempMatch[1]);
      const { tempHigh, tempLow } = this.data.thresholds;
      const isAlert = currentTemp > tempHigh || currentTemp < tempLow;
      this.setData({ temperatureAlert: isAlert });
      this.updateAlertList('温度', isAlert, currentTemp, tempHigh, tempLow, '°C');
    }
  },

  recheckHumAlert() {
    const humMatch = this.data.humidity.match(/(\d+)/);
    if (humMatch) {
      const currentHum = parseInt(humMatch[1]);
      const { humHigh, humLow } = this.data.thresholds;
      const isAlert = currentHum > humHigh || currentHum < humLow;
      this.setData({ humidityAlert: isAlert });
      this.updateAlertList('湿度', isAlert, currentHum, humHigh, humLow, '%');
    }
  },

  recheckLightAlert() {
    const lightMatch = this.data.light.match(/(\d+)/);
    if (lightMatch) {
      const currentLight = parseInt(lightMatch[1]);
      const { lightHigh, lightLow } = this.data.thresholds;
      const isAlert = currentLight > lightHigh || currentLight < lightLow;
      this.setData({ lightAlert: isAlert });
      this.updateAlertList('光照', isAlert, currentLight, lightHigh, lightLow, 'lux');
    }
  },

  updateAlertList(type, isAlert, currentValue, high, low, unit) {
    let newAlerts = [...this.data.activeAlerts];
    const alertMsg = `${type}${currentValue > high ? '过高' : '过低'}: ${currentValue}${unit}（阈值：${low}-${high}${unit}）`;

    if (isAlert && !newAlerts.some(item => item.startsWith(type))) {
      newAlerts.push(alertMsg);
      this.triggerAlert();
    } else if (!isAlert) {
      newAlerts = newAlerts.filter(item => !item.startsWith(type));
    }

    this.setData({ activeAlerts: newAlerts });
  },

  triggerAlert() {
    wx.vibrateShort();
  },

  // 连接管理
  closeWebSocket() {
    const { socketTask, isConnected } = this.data;
    if (socketTask && isConnected) {
      try {
        socketTask.close({ code: 1000, reason: '主动关闭连接' });
        this.addLog('已断开与服务器的连接');
      } catch (err) {
        this.addLog(`关闭连接异常: ${err.message}`, true);
      }
    }
    this.setData({
      isConnected: false,
      isConnecting: false,
      socketTask: null,
      systemStatus: '已断开',
      statusColor: '#64748b',
      autoMode: true,  // 断开时自动重置为自动模式
      autoControlStatus: '自动模式'
    });
  },

  onUnload() {
    this.closeWebSocket();
  },

  // 连接服务器
  connectWebSocket() {
    if (this.data.isConnected || this.data.isConnecting) return;

    this.setData({ 
      reconnectCount: 0,
      activeAlerts: [],
      isConnecting: true,
      systemStatus: '连接中...',
      statusColor: '#f59e0b'
    });

    this.addLog(`正在连接服务器: ${this.data.serverUrl}`);
    wx.showLoading({ title: '连接中...', mask: true });
    this.attemptEMQXConnection();
  },

  // 尝试连接
  attemptEMQXConnection() {
    const { reconnectCount, maxReconnect, serverUrl } = this.data;

    if (reconnectCount >= maxReconnect) {
      wx.hideLoading();
      this.addLog(`已尝试${maxReconnect}次连接失败，请检查网络`, true);
      this.setData({
        systemStatus: '连接失败',
        statusColor: '#ef4444',
        isConnecting: false
      });
      return;
    }

    const timeout = setTimeout(() => {
      const newCount = reconnectCount + 1;
      this.setData({ reconnectCount: newCount });
      this.addLog(`连接超时，第${newCount}次重试...`);
      this.attemptEMQXConnection();
    }, 8000);

    try {
      const socketTask = wx.connectSocket({
        url: serverUrl,
        protocols: ['mqtt'],
        success: () => {},
        fail: (err) => {
          clearTimeout(timeout);
          const newCount = reconnectCount + 1;
          this.setData({ reconnectCount: newCount });
          this.addLog(`连接失败: ${err.errMsg}，第${newCount}次重试`, true);
          setTimeout(() => this.attemptEMQXConnection(), 1000);
        }
      });

      socketTask.onOpen(() => {
        clearTimeout(timeout);
        wx.hideLoading();
        this.addLog('✅ 成功连接到服务器');
        this.setData({ 
          isConnected: true,
          isConnecting: false,
          socketTask: socketTask,
          systemStatus: '已连接',
          statusColor: '#22c55e',
          reconnectCount: 0
        });
        this.sendMQTTConnect();
        this.subscribeToTopics();
      });

      socketTask.onMessage((res) => {
        if (res.data instanceof ArrayBuffer) {
          this.parseMQTTMessage(res.data);
        }
      });

      socketTask.onClose((res) => {
        clearTimeout(timeout);
        if (this.data.isConnected) {
          this.addLog(`连接已断开: ${res.reason || '未知原因'}`, true);
          this.setData({ 
            isConnected: false,
            systemStatus: '已断开',
            statusColor: '#64748b'
          });
          setTimeout(() => {
            this.addLog('尝试重新连接...');
            this.attemptEMQXConnection();
          }, 2000);
        }
      });

      socketTask.onError((error) => {
        clearTimeout(timeout);
        const newCount = reconnectCount + 1;
        this.setData({ reconnectCount: newCount });
        this.addLog(`连接错误: ${error.errMsg}，第${newCount}次重试`, true);
        setTimeout(() => this.attemptEMQXConnection(), 1000);
      });

    } catch (error) {
      clearTimeout(timeout);
      const newCount = reconnectCount + 1;
      this.setData({ reconnectCount: newCount });
      this.addLog(`连接异常: ${error.message}，第${newCount}次重试`, true);
      setTimeout(() => this.attemptEMQXConnection(), 1000);
    }
  },

  // 发送MQTT连接报文
  sendMQTTConnect() {
    if (!this.data.isConnected || !this.data.socketTask) return;

    const clientId = 'wx_sensor_' + Math.random().toString(36).substring(2, 12);
    const clientIdBytes = new TextEncoder().encode(clientId);
    const clientIdLength = clientIdBytes.length;

    const variableHeaderLength = 10;
    const payloadLength = 2 + clientIdLength;
    const remainingLength = variableHeaderLength + payloadLength;

    const buffer = new Uint8Array(2 + remainingLength);
    let index = 0;

    buffer[index++] = 0x10;
    buffer[index++] = remainingLength;
    buffer[index++] = 0x00;
    buffer[index++] = 0x04;
    buffer[index++] = 0x4d;
    buffer[index++] = 0x51;
    buffer[index++] = 0x54;
    buffer[index++] = 0x54;
    buffer[index++] = 0x04;
    buffer[index++] = 0x02;
    buffer[index++] = 0x00;
    buffer[index++] = 0x3c;
    buffer[index++] = (clientIdLength >> 8) & 0xff;
    buffer[index++] = clientIdLength & 0xff;
    for (let i = 0; i < clientIdLength; i++) {
      buffer[index++] = clientIdBytes[i];
    }

    this.data.socketTask.send({
      data: buffer.buffer,
      fail: (err) => {
        this.addLog(`发送连接报文失败: ${err.errMsg}`, true);
      }
    });
  },

// 订阅主题
  subscribeToTopics() {
  if (!this.data.isConnected || !this.data.socketTask) return;

  const topics = this.data.mqttTopics;
  const topicList = [topics.envData]; // 只订阅传感器数据主题

  const validTopics = topicList.filter(topic => {
    if (!topic) {
      this.addLog('发现空主题，已过滤', true);
      return false;
    }
    const reg = /^[a-zA-Z0-9_\/-]+$/;
    if (!reg.test(topic)) {
      this.addLog(`主题 ${topic} 包含非法字符`, true);
      return false;
    }
    return true;
  });

  if (validTopics.length === 0) {
    this.addLog('没有合法的主题可订阅', true);
    return;
  }

  let payloadLength = 0;
  const topicBuffers = [];
  
  validTopics.forEach(topic => {
    const topicBytes = new TextEncoder().encode(topic);
    const topicLen = topicBytes.length;
    payloadLength += 2 + topicLen + 1;
    topicBuffers.push({ bytes: topicBytes, length: topicLen });
  });

  const packetId = 1;
  const variableHeaderLength = 2;
  const remainingLength = variableHeaderLength + payloadLength;
  const buffer = new Uint8Array(2 + remainingLength);
  let index = 0;

  buffer[index++] = 0x82;
  buffer[index++] = remainingLength;
  buffer[index++] = (packetId >> 8) & 0xff;
  buffer[index++] = packetId & 0xff;

  topicBuffers.forEach(topic => {
    buffer[index++] = (topic.length >> 8) & 0xff;
    buffer[index++] = topic.length & 0xff;
    for (let i = 0; i < topic.length; i++) {
      buffer[index++] = topic.bytes[i];
    }
    buffer[index++] = 0x00;
  });

  this.data.socketTask.send({
    data: buffer.buffer,
    success: () => {
      this.addLog(`已订阅主题: ${validTopics.join(', ')}`);
    },
    fail: (err) => {
      this.addLog(`订阅主题失败: ${err.errMsg}`, true);
    }
  });
},

  // 发送原始命令（STM32格式）- 新增
  sendRawCommand(rawCommand) {
    if (!this.data.isConnected || !this.data.socketTask) {
      this.addLog('请先连接设备', true);
      return false;
    }

    const topic = this.data.mqttTopics.deviceControl;
    const message = rawCommand + "\n";  // 添加换行符，STM32需要
    
    // 构建MQTT PUBLISH报文
    const topicBytes = new TextEncoder().encode(topic);
    const topicLength = topicBytes.length;
    const messageBytes = new TextEncoder().encode(message);
    const messageLength = messageBytes.length;

    const remainingLength = 2 + topicLength + messageLength;
    const buffer = new Uint8Array(2 + remainingLength);
    let index = 0;

    buffer[index++] = 0x30;  // PUBLISH报文类型
    buffer[index++] = remainingLength;
    buffer[index++] = (topicLength >> 8) & 0xff;
    buffer[index++] = topicLength & 0xff;
    
    for (let i = 0; i < topicLength; i++) {
      buffer[index++] = topicBytes[i];
    }
    
    for (let i = 0; i < messageLength; i++) {
      buffer[index++] = messageBytes[i];
    }

    this.data.socketTask.send({
      data: buffer.buffer,
      success: () => {
        this.addLog(`已发送原始命令: ${rawCommand}`);
        return true;
      },
      fail: (err) => {
        this.addLog(`发送原始命令失败: ${err.errMsg}`, true);
        return false;
      }
    });
  },

// 设备控制函数 - 发送JSON格式命令给Linux服务器
sendDeviceCommand(deviceType, command) {
  if (!this.data.isConnected || !this.data.socketTask) {
    this.addLog('请先连接设备', true);
    return false;
  }

  // ✅ 恢复为您原来的正确格式
  const controlData = {
    device: deviceType,
    command: command,
    timestamp: Date.now()  // 保持您原来的时间戳字段
  };
  
  const message = JSON.stringify(controlData);
  const topic = this.data.mqttTopics.deviceControl;
  
  // 发送MQTT PUBLISH报文（保持您原来的实现）
  const topicBytes = new TextEncoder().encode(topic);
  const topicLength = topicBytes.length;
  const messageBytes = new TextEncoder().encode(message);
  const messageLength = messageBytes.length;

  const remainingLength = 2 + topicLength + messageLength;
  const buffer = new Uint8Array(2 + remainingLength);
  let index = 0;

  buffer[index++] = 0x30;
  buffer[index++] = remainingLength;
  buffer[index++] = (topicLength >> 8) & 0xff;
  buffer[index++] = topicLength & 0xff;
  for (let i = 0; i < topicLength; i++) {
    buffer[index++] = topicBytes[i];
  }
  for (let i = 0; i < messageLength; i++) {
    buffer[index++] = messageBytes[i];
  }

  this.data.socketTask.send({
    data: buffer.buffer,
    success: () => {
      this.addLog(`已发送${deviceType}控制指令: ${command}`);
      return true;
    },
    fail: (err) => {
      this.addLog(`发送指令失败: ${err.errMsg}`, true);
      return false;
    }
  });
},

  // 灯光控制
  toggleLight() {
    if (!this.data.isConnected) {
      this.addLog('请先连接设备', true);
      return;
    }
    
    // 手动操作时自动切换到手动模式
    if (this.data.autoMode) {
      this.setData({ autoMode: false, autoControlStatus: '手动模式' });
      this.addLog('手动操作灯光，已切换到手动模式');
      this.sendRawCommand('MODE:MANUAL');
    }
    
    const newStatus = !this.data.lightStatus;
    this.setData({ lightStatus: newStatus });
    this.sendDeviceCommand('light', newStatus ? 'on' : 'off');
  },

  // 风扇控制
  toggleFan() {
    if (!this.data.isConnected) {
      this.addLog('请先连接设备', true);
      return;
    }
    
    // 手动操作时自动切换到手动模式
    if (this.data.autoMode) {
      this.setData({ autoMode: false, autoControlStatus: '手动模式' });
      this.addLog('手动操作风扇，已切换到手动模式');
      this.sendRawCommand('MODE:MANUAL');
    }
    
    const newStatus = !this.data.fanStatus;
    this.setData({ fanStatus: newStatus });
    this.sendDeviceCommand('fan', newStatus ? 'on' : 'off');
  },

  // 浇水控制
  triggerWatering() {
    if (!this.data.isConnected) {
      this.addLog('请先连接设备', true);
      return;
    }
    
    if (this.data.isWatering) {
      this.addLog('正在浇水中，请勿重复操作', true);
      return;
    }
  
    // 手动操作时自动切换到手动模式
    if (this.data.autoMode) {
      this.setData({ autoMode: false, autoControlStatus: '手动模式' });
      this.addLog('手动操作浇水，已切换到手动模式');
      this.sendRawCommand('MODE:MANUAL');
    }
  
    this.sendDeviceCommand('watering', 'start');
    this.setData({ isWatering: true });
    this.addLog('触发浇水操作（2秒后自动停止）');
  
    setTimeout(() => {
      this.sendDeviceCommand('watering', 'stop');
      this.setData({ isWatering: false });
      this.addLog('浇水完成');
    }, 2000);
  },

  // 电机左转控制
  motorLeftTurn() {
    if (!this.data.isConnected) {
        this.addLog('请先连接设备', true);
        return;
    }
    
    // 手动操作时自动切换到手动模式
    if (this.data.autoMode) {
      this.setData({ autoMode: false, autoControlStatus: '手动模式' });
      this.addLog('手动操作电机，已切换到手动模式');
      this.sendRawCommand('MODE:MANUAL');
    }
    
    // 直接发送左转命令，不需要状态切换
    this.sendDeviceCommand('motor', 'left');
    this.addLog('电机左转一个角度');
  },

  // 电机右转控制
  motorRightTurn() {
    if (!this.data.isConnected) {
        this.addLog('请先连接设备', true);
        return;
    }
    
    // 手动操作时自动切换到手动模式
    if (this.data.autoMode) {
      this.setData({ autoMode: false, autoControlStatus: '手动模式' });
      this.addLog('手动操作电机，已切换到手动模式');
      this.sendRawCommand('MODE:MANUAL');
    }
    
    // 直接发送右转命令，不需要状态切换
    this.sendDeviceCommand('motor', 'right');
    this.addLog('电机右转一个角度');
  },

  // MQTT消息解析
  parseMQTTMessage(data) {
    try {
      const view = new Uint8Array(data);
      if (view.length < 2) return;

      const packetType = view[0] >> 4;

      switch (packetType) {
        case 3: // PUBLISH报文
          this.parsePublishMessage(view);
          break;
        case 2: // CONNACK报文
          this.addLog('MQTT连接已确认');
          break;
        case 9: // SUBACK报文
          this.addLog('主题订阅已确认');
          break;
        default:
          break;
      }
    } catch (error) {
      this.addLog(`解析消息出错: ${error.message}`, true);
    }
  },

  // 解析PUBLISH消息
  parsePublishMessage(view) {
    let index = 1;

    // 解析剩余长度
    let remainingLength = 0;
    let multiplier = 1;
    let byte;
    do {
      byte = view[index++];
      remainingLength += (byte & 0x7F) * multiplier;
      multiplier *= 128;
      if (multiplier > 128 * 128 * 128) {
        throw new Error("剩余长度格式错误");
      }
    } while ((byte & 0x80) !== 0);

    // 解析主题名
    const topicLength = (view[index++] << 8) | view[index++];
    const topicBytes = view.subarray(index, index + topicLength);
    const topic = new TextDecoder().decode(topicBytes);
    index += topicLength;

    // 处理QoS>0
    if ((view[0] & 0x06) !== 0) {
      index += 2;
    }

    // 解析消息内容
    const messageBytes = view.subarray(index, index + (remainingLength - (topicLength + 2)));
    const message = new TextDecoder().decode(messageBytes);

    this.handlePublishedMessage(topic, message);
  },

  // 处理接收到的消息（仅处理环境数据）
// 处理接收到的消息（仅处理环境数据）
handlePublishedMessage(topic, message) {
  const topics = this.data.mqttTopics;
  
  if (topic === topics.envData) {
      // 🔥 修复：静默处理非JSON消息
      try {
          const envData = JSON.parse(message);
          
          // 处理传感器数据
          if (typeof envData.temperature === 'number') {
              const temp = Math.round(envData.temperature);
              this.setData({ temperature: `${temp} °C` });
              this.recheckTempAlert();
          }
          
          if (typeof envData.humidity === 'number') {
              const hum = Math.round(envData.humidity);
              this.setData({ humidity: `${hum} %` });
              this.recheckHumAlert();
          }
          
          if (typeof envData.light === 'number') {
              const light = Math.round(envData.light);
              this.setData({ light: `${light} lux` });
              this.recheckLightAlert();
          }
          
      } catch (e) {
          // 🎯 关键修改：静默忽略，不打印错误
          // 这样MODE:MANUAL等非JSON消息就不会报错了
      }
  }
}
});