// app.js 完整修正版
(() => {
  // 确保在小程序环境完全加载后执行 App 定义
  if (typeof App === 'function') {
    App({
      onLaunch() {
        // 展示本地存储能力
        const logs = wx.getStorageSync('logs') || []
        logs.unshift(Date.now())
        wx.setStorageSync('logs', logs)

        // 登录
        wx.login({
          success: res => {
            // 发送 res.code 到后台换取 openId, sessionKey, unionId
          }
        })
      },
      globalData: {
        userInfo: null
      }
    })
  } else {
    console.error('小程序环境未加载完成，App API 不可用');
  }
})();