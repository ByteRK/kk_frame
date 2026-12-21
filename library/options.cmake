# 控制子库启用与否

# Wi-Fi 相关库（跟随 ENABLED_WIFI）
set(USE_WPACTRL ${ENABLED_WIFI})
set(USE_NTPCLIENT ${ENABLED_WIFI})

# 键盘库（跟随 ENABLED_KEYBOARD）
set(USE_KEYBOARD ${ENABLED_KEYBOARD})

# 视频库（常驻编译，库内部决定开关逻辑）
set(USE_VIDEO            ON)

# 彩蛋小游戏库（纯代码界面，无独立 pak 资源）
set(USE_EGG              ON)

# 看门狗库（运行时由配置文件/环境变量/命令行决定是否启用）
set(USE_WATCHDOG         ON)

# 可独立配置的工具库
set(USE_HVTOOLS          OFF)       # hvTools 网络工具库
set(USE_FASTGAUSSIANBLUR ON)        # 快速高斯模糊库
set(USE_GAUSSFILTER      ON)        # 高斯滤波库
set(USE_GAUSSIANBLUR     ON)        # 高斯模糊库
set(USE_MD5              OFF)       # MD5 工具库
