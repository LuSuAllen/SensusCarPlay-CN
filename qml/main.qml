import QtQuick 2.0

Item {
    id: root
    width: 768; height: 1024
    property int placeX: 0
    property int placeY: 0
    property int placeWidth: 0
    property int placeHeight: 0
    property int banner: 0
    property int full: 0
    property int resizeEnabled: 0              // 工程模式：实时 CarPlay 磁贴（实验性，上游 1.0.18）
    property int tileVideo: 0                  // 磁贴里正在显示手机画面（不是状态卡片）
    property int touchWide: 748                // 触摸坐标映射宽度：手机画面放大到 912 时为 912（上游 1.0.18）
    property int videoWidth: 0
    property int videoHeight: 0
    property int videoY: 0
    property int activePane: 0
    property int nativeHost: 0
    property int running: 0
    property int ms: 0
    property int step: 0
    property int problem: 0
    property int wall: 0
    property int shownToPhone: 0
    property int phone: 0
    property int asked: 0
    property int joined: 0
    property int paired: 0
    property int verified: 0
    property int chip: 0
    property int session: 0
    property int offers: 0
    property int live: 0
    property int mainPictures: 0
    property int mainWidth: 0
    property int mainHeight: 0
    property int mapPictures: 0
    property int mapWidth: 0
    property int mapHeight: 0
    property int exported: 0
    property int now: 0
    property int playing: 0
    property int mainError: 0
    property int mapDecoder: 0
    property int mapDrawn: 0
    property int mapDisplay: 0
    property int soundKind: 0
    property int sounded: 0
    property int saving: 0
    property int wiped: 0
    property int sure: 0
    // 车况（原车 QtVictoriaIF）：是否有数据、是否记录过正常状态、门窗与胎压相对正常状态的掩码
    property int carHas: 0
    property int carKnown: 0
    property int carAny: 0
    property int carRecorded: 0
    property int carUnitFuel: 0
    property int carUnitSpeed: 0
    property int carUnitDist: 0
    property int carAvgFuel: 0
    property int carFuelTenths: 0
    property int carNowTenths: 0
    property int carAvgSpeed: 0
    property int carFuelNow: 0
    property int carReach: 0
    property int carOpen: 0
    property int carTyres: 0
    // 随车启动（上游 1.0.0）：开关状态与保存失败提示
property int autoStart: 0
property int oldMusic: 0                             // 音乐走 1.0.7 之前的老输出方式
property int autoFailed: 0                           // 1 无法修改，2 自己关掉了
    // 复制车机屏幕程序到 U 盘（上游 1.0.0）：1 进行中，2 完成，3 无 U 盘，4 失败
    property int libraries: 0
    property int libraryDone: 0
    property int libraryCount: 0
    property int libraryKept: 0
    property int libraryCopying: 0
    // AOA / CarLife 探针（1.0.13）：0 未运行，1 探测中，2 完成，3 失败
    property int aoaState: 0
    property int aoaStage: 0        // 0 等手机，1 找到手机，2 切换中，3 已切换，4 读数据，5 结束
    property int stickReady: 0      // 车机检测到可写外接存储（U 盘或 MTP 手机挂载的 \UH 目录）
    property int stickCount: 0      // 检测到的外接存储位置个数
    property int exportState: 0     // 0 未导出 1 已写入 2 无存储 3 写入失败（不受 CarPlay 状态覆盖）
    property int savedCount: 0      // 最近一次成功写入的存储位置个数
    property bool engLogOpen: false // 工程模式里的全屏实时日志页
    property string logTail: ""     // 车机内存里的最新日志尾部
    property string aoaSaveText: exportState===1 ? (" 日志已写入 " + savedCount + " 个存储位置（U 盘 / MTP 手机的 SensusCarPlay 文件夹）。") : exportState===3 ? " 保存失败：存储位置不可写。" : (stickReady ? " 可点下方“保存日志到手机”按钮随时导出。" : " 手机需切到「文件传输(MTP)」或插 U 盘才能落盘；也可打开「实时日志」直接看。")
property string aoaNoteText: running===1 || blue===1 ? "AOA 探测：请先断开 CarPlay / 停止无线测试后再点（探测会占用 USB 口，不需要 U 盘）。" :
        aoaState===1 ? ("AOA 探测中" + (aoaStage===4 ? "（读取手机发来的数据，30 秒）…" : aoaStage===3 ? "（手机已切换，准备读取）…" : aoaStage===1 || aoaStage===2 ? "（正在把手机切换为配件模式）…" : "（等待安卓手机）…") + " 探测不需要 U 盘，日志会保存在车机内。") :
        aoaState===2 ? "AOA 探测完成：手机已进入配件模式。" + aoaSaveText :
        aoaState===3 ? "AOA 探测未连通：手机未进入配件模式或读取失败。" + aoaSaveText :
        "AOA 探测：插上安卓手机（车机原生 Android Auto 的 USB 口）后点按钮，约 90 秒；探测不需要 U 盘，日志先存在车机内，之后插上 U 盘可随时导出；仅停车时测试。"
    // 无线 CarPlay：1 测试中，2 已结束，3 意外中断。blueStep：走到第几步；hotspot：1 已就绪，2 没被告知，3 打不开；
    // knocks：1 我们的应答丢了，2 手机连进来了；far：1 热点上有设备应答车机，2 在热点上找到了 iPhone，4 它同意连接
    property int blue: 0
    property int blueStep: 0
    property int blueError: 0
    property int hotspot: 0
    property int knocks: 0
    property int far: 0
    property bool eng: false               // 工程模式（隐藏入口：轻点右下角版本号 5 次）
    property string versionText: "1.0.24-beta-cn-logtest"  // 1.0.24 beta cn logtest
    property string blueGuide: "无线测试："+(blue===1 ?
        (now ? (mainPictures ? "成功，CarPlay 已在无数据线的情况下运行。" : "iPhone 已连接，等待画面。") : live ? "iPhone 断开了，可能稍后回来。" : joined ? "iPhone 已通过 Wi-Fi 连上，请解锁并允许 CarPlay。" :
         blueStep<2 ? "正在启动。" : blueStep===2 ? "请在 iPhone 上关闭再打开蓝牙。一分钟内没有反应的话，在 iPhone 上删除这台车并重新配对。" :
         blueStep<7 ? "iPhone 正在与我们通信，请稍候。" :
         blueStep===7 ? (hotspot===2 || hotspot===3 ? "请打开车机的 Wi-Fi 热点设置并开启热点。" : "iPhone 需要 Wi-Fi，正在准备车机热点。") :
         far>=4 ? "iPhone 已同意连接，请解锁并稍候。" : far>=2 ? "已在热点上找到 iPhone，正在请求它连接。" : "请确认 iPhone 已连接到车机热点，然后等待。") :
        (mainPictures ? "成功，CarPlay 已在无数据线的情况下运行。" : live ? "iPhone 已连接，但没有画面。" : joined ? "iPhone 已通过 Wi-Fi 连上，但未完成连接。" :
         blue===3 ? "意外停止了。" :
         blueStep<2 ? "车机没有让我们连入，错误码 "+blueError+"。" : blueStep===2 ? "iPhone 没有来。" :
         blueStep<5 ? "iPhone 来了，但没有接受我们。" : blueStep===5 ? "iPhone 接受了我们，但没有接受签名。" :
         blueStep===6 ? "iPhone 接受了我们，但没有请求 CarPlay。" : blueStep===7 ? "车机没有把热点交给我们。" :
         knocks===1 ? "iPhone 通过 Wi-Fi 呼叫了我们，但我们的应答没有回去。" : far>=4 ? "iPhone 同意连接，但没能连上我们。" : far>=2 ? "已在热点上找到 iPhone，但它没有同意连接。" : far===1 ? "热点上有设备应答，但没有带 CarPlay 的 iPhone。" : "热点上没有任何东西应答车机。")+(exported===1 ? " 日志已保存到 U 盘。" : " 可将日志保存到 U 盘。"))
    Timer { running: !!sure; interval: 5000; onTriggered: sure=0 }
    onRunningChanged: sure=0
    signal wantsFullScreen()
    signal probe(int what)
    property bool over: running>1
    property string guide: running===4 ? "接收器没有启动。" :
        running===3 ? "接收器意外停止了，请将日志保存到 U 盘。" :
        running===2 ? (problem ? "接收器无法启动。" : live ? "已断开。" : joined ? "iPhone 已加入，但没有完成连接。" : phone ? "已找到 iPhone，但没有连接上。" : "车机没有看到 iPhone。")+(exported===1 ? " 日志已保存到 U 盘。" : " 可将日志保存到 U 盘。") :
        running===1 ? (saving ? "正在保存日志和分析文件，请勿拔出 U 盘。" : step<2 ? "正在准备接收器，请先不要插上 iPhone。" :
                       now ? (mainError ? "iPhone 已连接，但中控画面不工作，请停止并保存日志。" : "iPhone 已连接。") :
                       live ? "iPhone 已断开，请重新插线或停止接收器。" :
                       joined ? "iPhone 正在连接，请解锁并允许 CarPlay。" :
                       phone ? "正在呼叫 iPhone，请解锁并允许 CarPlay。" :
                               "现在请解锁 iPhone 并插上数据线。") :
        "请拔下 iPhone，然后点“连接”。"
    // 0 未到达，1 正常，2 失败
    function none(text) { return over ? text : "等待中" }
    function row(name,good,bad,yes,no) { return [name, good ? yes : bad ? no : none("未到达"), good ? 1 : bad ? 2 : 0] }
    property var rows: [
        row("车机防火墙", wall===1, wall, "已放行", "错误 "+(wall&65535)),
        row("接收器", shownToPhone===1, shownToPhone || problem, "已宣告", "错误 "+(problem || (shownToPhone&65535))),
        row("iPhone", asked>=200 && asked<300, asked, "已接听", asked===1 ? "无应答" : "拒绝："+asked),
        row("连接到我们", joined, false, "是", ""),
        row("配对", verified===1, verified===2 || paired===2, "完成", "被拒绝"),
        row("Apple 认证", chip>0 && chip<65536, chip>=65536, "已签名", "芯片未签名"),
        row("声音", sounded, false, soundKind===1 ? "音乐" : soundKind===2 ? "语音" : "已收到", ""),
        row("中控画面", mainPictures && !mainError, mainError, mainWidth+" × "+mainHeight+"   •   "+mainPictures, "错误 "+mainError),
        row("仪表地图", mapDrawn && !mapDecoder && !mapDisplay, mapDecoder || mapDisplay, "已绘制   •   "+mapDrawn, mapDisplay ? "显示错误 "+mapDisplay : "解码错误 "+(mapDecoder&65535))
    ]
    property string libraryButtonText: libraries===1 ? "正在复制屏幕程序…" + (root.libraryCount ? " " + root.libraryDone + " / " + root.libraryCount : "") : libraries===2 ? "已保存 "+libraryKept+" / "+libraryCount+" 个文件" : libraries===3 ? "未找到 U 盘（再点一次重试）" : libraries===4 ? "复制失败（再点一次重试）" : !stickReady ? "未检测到 U 盘" : "复制屏幕程序到 U 盘"
    property string autoNoteText: autoFailed===2 ? "它自己关掉了：最近两次随车启动时应用都没有打开。你可以再次开启。" :
        autoFailed ? "随车启动设置未能保存，请关闭应用后重开再试。" :
        autoStart ? "已开启（实验性）：车辆启动约一分钟后自动准备接收；下次启动后请手动打开一次本应用，之后才会保持开启。如果应用没有打开，请再重启一次车辆，或插上 U 盘并在根目录放一个名为 SensusCarPlay-off 的文件。" :
        "已关闭。实验性功能：开启后，插上 iPhone 时会自动打开全屏。"
    // ------- 普通用户界面（简洁版） -------
    property bool homeError: running===3 || running===4 || (running===2 && problem!==0)
    property string homeChip: blue===1 ? "无线测试" :
        running===1 ? (now ? "已连接" : saving ? "保存中" : "连接中") :
        running===2 ? (problem ? "未启动" : "已断开") :
        homeError ? "异常" : "未连接"
    property string homeDot: homeError ? "#FF8E7A" : (running===1 && blue!==1) ? "#6FE38F" : "#FFC46B"
    property string homeTitle: blue===1 ? "无线测试中" :
        running===1 ? (saving ? "正在保存日志" : now ? "CarPlay 已连接" : step<2 ? "正在准备" : (phone || joined) ? "正在连接 iPhone" : "正在连接 iPhone") :
        running===2 ? (problem ? "无法启动" : "已断开") :
        homeError ? "连接异常" : "未连接"
    property string homeDesc: blue===1 ? (blueStep===2 ? "请在 iPhone 上关闭再打开蓝牙；若一分钟内没有反应，请在 iPhone 上删除这台车后重新配对。" :
            blueStep<2 ? "请稍候，正在启动无线测试。" : blueStep<7 ? "iPhone 正在与车机通信，请稍候。" :
            blueStep===7 ? "请打开车机的 Wi-Fi 热点设置并开启热点。" :
            far>=4 ? "iPhone 已同意连接，请解锁并稍候。" : far>=2 ? "已在热点上找到 iPhone，正在请求连接。" : "请确认 iPhone 已连接到车机热点，然后等待。") :
        running===1 ? (saving ? "请勿拔出 U 盘，完成后会自动提示。" : now ? "画面、声音与仪表地图已就绪。" :
            step<2 ? "正在准备接收器，请稍候。" : "请解锁 iPhone，并允许 CarPlay 连接。") :
        running===2 ? (problem ? "接收器无法启动，请重新连接；若仍不行，请打开工程模式保存日志。" :
            live ? "连接已断开。重新插好数据线，再点下方按钮连接。" : "已断开。插好数据线后，点下方按钮连接。") :
        homeError ? "连接意外停止，请点下方按钮重试；若仍不行，请在工程模式保存日志。" :
        "用数据线连接 iPhone，然后点下方按钮开始。"
    property string homeButtonText: blue===1 ? "改用有线连接" : running===1 ? "断开连接" : (running===2 || running===3 || running===4) ? "重新连接" : "连接 CarPlay"
    property bool homeButtonQuiet: blue!==1 && running===1
    property string saveText: exported===1 ? "日志已保存" : exported===3 ? "日志保存失败（点此重试）" : (stickReady ? "保存日志(U盘/手机)" : "未检测到存储")
    // 车况文字：单位由车辆给出。平均油耗与瞬时油耗从 AppSettingLib（APS_UserDataSetting）读取，已是 0.1
    // 单位（carFuelTenths / carNowTenths=1），按车辆单位换算；平均油耗读不到时退回 QtVictoriaIF 的数值，按
    // 数值判断是否为 0.1 单位（L/100km、km/L 大于 30 或 mpg 大于 100 时）。续航为整数（与 Lysview 的
    // qml/Car.qml、view/gauge.c 一致）。QtVictoriaIF 的平均车速在部分车机上于 4 与 200+ km/h 之间跳动
    // （1.0.21 实车反馈），不可显示；只写入 view.log 的 raw 字段。车本身不提供当前车速。
    // 门窗/胎压与记录的“正常状态”比较
    property var carFuelUnits: ["L/100km", "km/L", "mpg", "mpg (US)"]
    property var carDistUnits: ["km", "mi"]
    property var carDoorNames: ["左前门", "右前门", "左后门", "右后门", "尾门", "左前窗", "右前窗", "左后窗", "右后窗", "天窗"]
    property var carTyreNames: ["左前", "右前", "左后", "右后"]
    property int carFuelStep: carFuelTenths ? 10 : (carAvgFuel > (carUnitFuel > 1 ? 100 : 30) ? 10 : 1)
    property int carNowStep: carNowTenths ? 10 : 1
    function carAmount(value, units, unit, step) {
        if(value <= 0 || value >= 10000 || unit < 0 || unit >= units.length) return "—"
        return (value / step).toFixed(step > 1 ? 1 : 0) + " " + units[unit]
    }
    // 磁贴标题条：车机在我们的磁贴顶部留出标题区（与它自己的磁贴标题一样高），由我们画出图标与名称（上游 1.0.18）。
    Rectangle {
        objectName: "header"
        visible: !!activePane && banner>0
        // All of the part where the touches are the radio's. Icon and words stand in line with those of the radio's tiles above
        x: placeX; y: placeY-banner; width: placeWidth; height: Math.max(0,banner-6)
        color: "#17171d"; clip: true
        Rectangle { objectName: "logoField"; width: 160; height: parent.height; color: "#2a2c34" }
        Image { objectName: "logo"; x: 80-width/2; anchors.verticalCenter: parent.verticalCenter; width: Math.min(106,parent.height-8); height: width; smooth: true; source: "logo.png" }
        Text {
            objectName: "headerText"
            x: 172; anchors.verticalCenter: parent.verticalCenter
            font.pixelSize: 40; color: "white"; text: "CarPlay+"
        }
    }
    function carList(mask, names) {
        var out = []
        for(var i = 0; i < names.length; i++) if(mask & (1 << i)) out.push(names[i])
        return out.join("、")
    }
    property string carReachText: (carReach > 0 && carReach < 10000 && carUnitDist >= 0 && carUnitDist < 2) ? (carReach + " " + carDistUnits[carUnitDist]) : "—"
    property string carFuelText: carAmount(carAvgFuel, carFuelUnits, carUnitFuel, carFuelStep)
    property string carNowText: carAmount(carFuelNow, carFuelUnits, carUnitFuel, carNowStep)
    property string carOpenText: carOpen ? (carList(carOpen, carDoorNames) + "未关") : "全部关闭"
    property string carTyreText: carTyres ? (carList(carTyres, carTyreNames) + "轮胎压力需检查") : "正常"
    // 磁贴卡片上的状态文字
    property bool tileBad: blue===3 || running===3 || running===4 || (blue!==1 && running===2 && problem!==0)
    property string tileStatus: blue===1 ? "无线测试中" :
        running===1 ? (now ? "CarPlay 已连接" : saving ? "正在保存日志" : "正在连接") :
        running===2 ? (live ? "已断开" : "未连接") : running===3 || running===4 ? "接收器异常" : "未连接"
    property string tileDesc: blue===1 ? "正在测试无线 CarPlay，打开全屏可停止测试或改用有线连接。" :
        running===1 ? (now ? "CarPlay 正在运行，点下方按钮回到全屏。" : saving ? "正在把日志保存到 U 盘，请勿拔出。" : "正在连接 iPhone，请解锁并允许 CarPlay。") :
        running===2 ? "重新插好数据线，点下方按钮打开全屏重新连接。" :
        running===3 || running===4 ? "连接异常，点下方按钮打开全屏重试或保存日志。" :
        "点下方按钮打开全屏，用数据线连接 iPhone。"
    property string tileButton: running===1 && now ? "继续 CarPlay  ›" : "打开  ›"
    Rectangle {
        id: pane
        visible: activePane || !nativeHost
        x: placeX; y: placeY
        width: placeWidth || root.width; height: placeHeight || root.height
        color: banner && !tileVideo ? "#17171d" : "#07131d"; radius: banner ? 26 : 0; clip: true

        // ======== 普通用户界面（简洁版） ========
        Item {
            id: simplePage
            objectName: "simplePage"
            anchors.fill: parent
            visible: (!!full || !nativeHost) && !root.eng
            Rectangle {
                anchors.fill: parent; color: "#07131D"
                gradient: Gradient {
                    GradientStop { position: 0.0; color: "#0E2434" }
                    GradientStop { position: 0.45; color: "#091925" }
                    GradientStop { position: 1.0; color: "#07131D" }
                }
            }
            Text {
                id: brand
                x: 36; y: 26; font.pixelSize: 25; font.bold: true; color: "#DCEBF4"
                text: "CarPlay+"
            }
            Rectangle {
                id: homeChipBox
                anchors.right: parent.right; anchors.rightMargin: 36; y: 20
                height: 44; radius: 22; width: chipRow.width + 40
                color: "#10222F"; border.color: "#234355"; border.width: 1
                Row {
                    id: chipRow; anchors.centerIn: parent; spacing: 10
                    Rectangle { width: 12; height: 12; radius: 6; anchors.verticalCenter: parent.verticalCenter; color: homeDot }
                    Text { objectName: "homeChip"; font.pixelSize: 21; color: "#DCEBF4"; text: homeChip }
                }
            }
            Image {
                id: hero
                anchors.horizontalCenter: parent.horizontalCenter
                y: Math.round(parent.height * 0.09)
                width: 136; height: 136
                source: "../tile.png"; sourceSize: Qt.size(136, 136); smooth: true
            }
            Text {
                id: homeTitleText
                objectName: "homeTitle"
                anchors.horizontalCenter: parent.horizontalCenter
                anchors.top: hero.bottom; anchors.topMargin: 4
                width: Math.min(parent.width - 96, 640)
                horizontalAlignment: Text.AlignHCenter; wrapMode: Text.WordWrap
                font.pixelSize: 46; font.bold: true; color: "#FFFFFF"
                text: root.homeTitle
            }
            Text {
                id: homeDescText
                objectName: "homeDesc"
                anchors.horizontalCenter: parent.horizontalCenter
                anchors.top: homeTitleText.bottom; anchors.topMargin: 14
                width: Math.min(parent.width - 80, 640)
                horizontalAlignment: Text.AlignHCenter; wrapMode: Text.WordWrap
                font.pixelSize: 26; lineHeight: 1.25; color: "#A7BCCA"
                text: root.homeDesc
            }
            // 车况卡片：续航、平均油耗、瞬时油耗，以及门窗/尾门/天窗与胎压（平均车速读数不可靠，不显示）
            Rectangle {
                id: carCard
                objectName: "carCard"
                anchors.horizontalCenter: parent.horizontalCenter
                anchors.bottom: homeButton.top; anchors.bottomMargin: 20
                width: parent.width - 96; height: 176; radius: 22
                color: "#0C1F2D"; border.color: "#1E3E52"; border.width: 1
                Row {
                    id: carMetrics
                    x: 22; y: 14; width: parent.width - 44
                    Repeater {
                        model: 3
                        Item {
                            width: carMetrics.width / 3; height: 62
                            Text { anchors.horizontalCenter: parent.horizontalCenter; font.pixelSize: 16; color: "#7C96A7"; text: ["续航里程","平均油耗","瞬时油耗"][index] }
                            Text {
                                objectName: "carMetric" + index
                                anchors.horizontalCenter: parent.horizontalCenter; y: 24
                                font.pixelSize: 25; font.bold: true; color: "#E6F2F8"
                                text: [root.carReachText, root.carFuelText, root.carNowText][index]
                            }
                        }
                    }
                }
                Rectangle { x: 22; y: 82; width: parent.width - 44; height: 1; color: "#1B3648" }
                Text {
                    objectName: "carOpen"
                    x: 22; y: 90; width: parent.width - 44
                    font.pixelSize: 18; color: "#B9CAD6"; elide: Text.ElideRight
                    text: "门 / 窗：" + (root.carHas ? (root.carKnown ? root.carOpenText : "未记录正常状态") : "—")
                }
                Text {
                    objectName: "carTyre"
                    x: 22; y: 116; width: parent.width - 44
                    font.pixelSize: 18; color: root.carTyres ? "#FFA08C" : "#B9CAD6"; elide: Text.ElideRight
                    text: "胎压：" + (root.carHas ? (root.carKnown ? root.carTyreText : "未记录正常状态") : "—")
                }
                Text {
                    objectName: "carNote"
                    x: 22; y: 146; width: parent.width - 44
                    font.pixelSize: 15; color: "#6F8898"; elide: Text.ElideRight
                    text: !root.carHas ? "未收到车辆数据" : !root.carKnown ? "在工程模式里记录一次车辆正常状态" :
                          (root.carOpen || root.carTyres) ? "与记录的车辆正常状态不一致，请检查" : "车辆状态正常"
                }
            }
            Rectangle {
                id: homeButton
                objectName: "homeButton"
                anchors.horizontalCenter: parent.horizontalCenter
                anchors.bottom: parent.bottom; anchors.bottomMargin: 140
                width: parent.width - 96; height: 100; radius: 26
                color: homeButtonQuiet ? "#12283A" : "#63D97E"
                border.color: homeButtonQuiet ? "#2F556D" : "#63D97E"; border.width: 2
                opacity: homeTap.pressed ? 0.85 : 1.0
                Text {
                    anchors.centerIn: parent
                    font.pixelSize: 32; font.bold: true
                    color: homeButtonQuiet ? "#E6F2F8" : "#04121C"
                    text: homeButtonText
                }
                MouseArea {
                    id: homeTap; anchors.fill: parent; enabled: libraries !== 1
                    onClicked: {
                        if(blue===1) root.probe(1);
                        else if(running===1) root.probe(3);
                        else root.probe(1);
                    }
                }
            }
            Item {
                id: footer
                anchors.horizontalCenter: parent.horizontalCenter
                anchors.bottom: parent.bottom; anchors.bottomMargin: 46
                width: parent.width - 72; height: 44
                Item {
                    id: saveItem
                    anchors.verticalCenter: parent.verticalCenter; anchors.left: parent.left
                    width: saveLabel.width; height: 44
                    Text { id: saveLabel; anchors.verticalCenter: parent.verticalCenter; font.pixelSize: 20; color: root.stickReady ? "#7C96A7" : "#4f6573"; text: libraries===1 ? "正在复制屏幕程序…" + (root.libraryCount ? " " + root.libraryDone + " / " + root.libraryCount : "") : saveText }
                    MouseArea { objectName: "homeSave"; anchors.fill: parent; enabled: root.stickReady===1; onClicked: root.probe(2) }
                }
                Item {
                    id: verItem
                    anchors.verticalCenter: parent.verticalCenter; anchors.right: parent.right
                    width: verLabel.width + 24; height: 44
                    property int taps: 0
                    Timer { id: tapReset; interval: 2500; onTriggered: verItem.taps = 0 }
                    Text { id: verLabel; anchors.centerIn: parent; font.pixelSize: 18; color: "#55707F"; text: "v" + versionText }
                    MouseArea {
                        objectName: "engEntry"; anchors.fill: parent
                        onClicked: { verItem.taps++; tapReset.restart();
                            if(verItem.taps>=5) { verItem.taps=0; tapReset.stop(); root.eng=true } }
                    }
                }
            }
        }

        // ======== 工程模式（原有界面 + 随车启动 + 复制屏幕程序） ========
        Item {
            id: engPage
            objectName: "engPage"
            anchors.fill: parent
            visible: (!!full || !nativeHost) && root.eng
            Rectangle { anchors.fill: parent; color: "#07131d" }
            Text {
                id: title
                x: 28; y: 18; font.pixelSize: 30; color: "white"; text: "CarPlay+"
            }
            Text {
                id: engHead
                objectName: "engBack"
                anchors.right: parent.right; anchors.rightMargin: 28; anchors.baseline: title.baseline
                font.pixelSize: 21; color: "#9db6c4"
                text: (running===1 ? Math.floor(ms/1000)+" 秒" : versionText) + "  ·  退出工程模式 ›"
                MouseArea { anchors.fill: parent; onClicked: { root.eng = false; root.engLogOpen = false } }
            }
            Text {
                id: help
                x: 28; anchors.top: title.bottom; anchors.topMargin: 8; width: parent.width-56
                wrapMode: Text.WordWrap; font.pixelSize: 22; color: running===3 || running===4 ? "#ffca81" : "#77e4d3"
                text: blue ? blueGuide : guide
            }
            Column {
                id: rowsCol
                x: 28; anchors.top: help.bottom; anchors.topMargin: 8; width: parent.width-56
                Repeater {
                    model: 9
                    Item {
                        width: parent.width; height: 42
                        Rectangle { width: parent.width; height: 1; color: "#1d3444" }
                        Text { anchors.verticalCenter: parent.verticalCenter; font.pixelSize: 23; color: "white"; text: rows[index][0] }
                        Text {
                            objectName: "row"+index
                            anchors.verticalCenter: parent.verticalCenter; anchors.right: parent.right; font.pixelSize: 23
                            color: ["#9db6c4","#44dec4","#ffca81"][rows[index][2]]; text: rows[index][1]
                        }
                    }
                }
            }
            Text {
                id: autoNote
                objectName: "autoNote"
                x: 28; anchors.top: rowsCol.bottom; anchors.topMargin: 8; width: parent.width-56
                wrapMode: Text.WordWrap; font.pixelSize: 18; color: autoFailed ? "#ffca81" : "#9db6c4"
                text: root.autoNoteText
            }
            Row {
                id: extras
                x: 28; anchors.top: autoNote.bottom; anchors.topMargin: 8; spacing: 12
                Rectangle {
                    objectName: "autoSwitch"
                    width: 214; height: 54; radius: 12; color: "#0f2431"; border.color: "#1e3e52"; border.width: 1
                    Text { x: 16; anchors.verticalCenter: parent.verticalCenter; font.pixelSize: 21; color: "white"; text: "随车启动" }
                    Rectangle {
                        anchors.right: parent.right; anchors.rightMargin: 14; anchors.verticalCenter: parent.verticalCenter
                        width: 64; height: 34; radius: 17; color: autoStart ? "#44dec4" : "#2b4352"
                        Rectangle { x: autoStart ? 33 : 3; y: 3; width: 28; height: 28; radius: 14; color: "white" }
                    }
                    MouseArea { anchors.fill: parent; enabled: libraries!==1; onClicked: root.probe(autoStart ? 8 : 7) }
                }
                Rectangle {
                    objectName: "button4"
                    width: 300; height: 54; radius: 12; color: copyTap.enabled ? "#c9b8ff" : "#2b4352"
                    Text {
                        anchors.centerIn: parent; font.pixelSize: 19; color: copyTap.enabled ? "#07131d" : "#9db6c4"
                        text: root.libraryButtonText
                    }
                    MouseArea { id: copyTap; anchors.fill: parent; enabled: running!==1 && blue!==1 && libraries!==1 && stickReady===1; onClicked: root.probe(6) }
                }
                Rectangle {
                    objectName: "musicButton"
                    width: 164; height: 54; radius: 12; color: musicTap.pressed ? "#2b4352" : "#0f2431"; border.color: "#1e3e52"; border.width: 1
                    Text {
                        anchors.centerIn: parent; font.pixelSize: 19; color: oldMusic ? "#ffca81" : "#77e4d3"
                        text: oldMusic ? "音乐：旧方式" : "音乐：媒体"
                    }
                    MouseArea { id: musicTap; anchors.fill: parent; enabled: libraries!==1; onClicked: root.probe(oldMusic ? 9 : 10) }
                }
            }
            Row {
                id: extras2
                x: 28; anchors.top: extras.bottom; anchors.topMargin: 8; spacing: 14
                Rectangle {
                    objectName: "carNormal"
                    width: 300; height: 54; radius: 12
                    color: carTap.pressed ? "#2b4352" : (root.carKnown ? "#123340" : "#0f2431")
                    border.color: root.carKnown ? "#44dec4" : "#1e3e52"; border.width: 1
                    Text {
                        anchors.centerIn: parent; font.pixelSize: 19
                        color: root.carKnown ? "#77e4d3" : "#dcebf4"
                        text: root.carKnown ? "已记录车况正常状态" : (root.carRecorded===2 ? "记录失败，请重试" : "记录车况正常状态")
                    }
                    MouseArea { id: carTap; anchors.fill: parent; enabled: libraries!==1; onClicked: root.probe(11) }
                }
                Rectangle {
                    objectName: "aoaButton"
                    width: 190; height: 54; radius: 12
                    color: !aoaTap.enabled ? "#2b4352" : aoaTap.pressed ? "#2b4352" : (aoaState===1 ? "#123340" : "#0f2431")
                    border.color: aoaState===1 ? "#44dec4" : "#1e3e52"; border.width: 1
                    Text {
                        anchors.centerIn: parent; font.pixelSize: 19
                        color: !aoaTap.enabled ? "#9db6c4" : (aoaState===1 ? "#77e4d3" : "#dcebf4")
                        text: aoaState===1 ? "AOA 探测中…" : "AOA 探测"
                    }
                    MouseArea { id: aoaTap; anchors.fill: parent; enabled: libraries!==1 && aoaState!==1 && running!==1 && blue!==1; onClicked: root.probe(12) }
                }
                Rectangle {
                    objectName: "engLogButton"
                    width: 166; height: 54; radius: 12
                    color: logTap.pressed ? "#2b4352" : "#0f2431"
                    border.color: "#44dec4"; border.width: 1
                    Text { anchors.centerIn: parent; font.pixelSize: 19; color: "#77e4d3"; text: "实时日志 ›" }
                    MouseArea { id: logTap; anchors.fill: parent; onClicked: root.engLogOpen = true }
                }
            }
            Row {
                id: extras3
                x: 28; anchors.top: extras2.bottom; anchors.topMargin: 8; spacing: 12
                Rectangle {
                    objectName: "tileSwitch"
                    width: 286; height: 54; radius: 12; color: "#0f2431"; border.color: resizeEnabled ? "#44dec4" : "#1e3e52"; border.width: 1
                    opacity: tileTap.enabled ? 1 : 0.5
                    Text { x: 16; anchors.verticalCenter: parent.verticalCenter; font.pixelSize: 19; color: "white"; text: "实时磁贴（实验性）" }
                    Rectangle {
                        anchors.right: parent.right; anchors.rightMargin: 14; anchors.verticalCenter: parent.verticalCenter
                        width: 64; height: 34; radius: 17; color: resizeEnabled ? "#44dec4" : "#2b4352"
                        Rectangle { x: resizeEnabled ? 33 : 3; y: 3; width: 28; height: 28; radius: 14; color: "white" }
                    }
                    MouseArea { id: tileTap; anchors.fill: parent; enabled: running!==1 && blue!==1 && libraries!==1; onClicked: root.probe(resizeEnabled ? 14 : 13) }
                }
            }
            Text {
                id: carNormalNote
                objectName: "carNormalNote"
                x: 28; anchors.top: extras3.bottom; anchors.topMargin: 6; width: parent.width-56
                wrapMode: Text.WordWrap; font.pixelSize: 15; color: "#7f98a6"
                text: root.carKnown ? "车况正常状态：已记录；之后门窗或胎压偏离时会标出。" : "车况正常状态：未记录。车辆通电、门窗全关且胎压正常时，点上方按钮记录一次。"
            }
            Text {
                id: aoaNote
                objectName: "aoaNote"
                x: 28; anchors.top: carNormalNote.bottom; anchors.topMargin: 4; width: parent.width-56
                wrapMode: Text.WordWrap; font.pixelSize: 15; color: aoaState===3 ? "#ffca81" : "#7f98a6"
                text: root.aoaNoteText
            }
            Text {
                id: stickNote
                objectName: "stickNote"
                x: 28; anchors.top: aoaNote.bottom; anchors.topMargin: 4; width: parent.width-56
                wrapMode: Text.WordWrap; font.pixelSize: 15; color: stickReady ? "#77e4d3" : "#7f98a6"
                text: "存储：" + (stickReady ? ("已连 " + root.stickCount + " 个位置，保存时全部写入") : "无 U盘/MTP手机（切文件传输模式可直存手机）")
            }
            Text {
                id: license
                x: 28; anchors.top: stickNote.bottom; anchors.topMargin: 4; width: parent.width-56
                wrapMode: Text.WordWrap; font.pixelSize: 16; color: "#7f98a6"
                text: "基于 Lasse Heitgres 的 LIVI（https://github.com/f-io/LIVI），GPL-3.0，不提供任何担保。"
            }
            Row {
                anchors.bottom: parent.bottom; anchors.bottomMargin: 24; x: 28; spacing: 12
                Repeater {
                    model: 4
                    Rectangle {
                        objectName: "button"+index
                        width: (pane.width-92)/4; height: 78; radius: 12
                        color: !tap.enabled ? "#2b4352" : index===3 ? "#8fc7ff" : index===2 ? (sure ? "#ff9b8a" : "#9db6c4") : index ? "#ffe494" : "#44dec4"
                        Text {
                            anchors.centerIn: parent; font.pixelSize: index===1 ? 18 : 20; color: tap.enabled ? "#07131d" : "#9db6c4"
                            text: index===3 ? (blue===1 ? "停止测试" : "无线测试") : index===2 ? (sure ? "确认清除？" : ["清除数据","数据已清除","部分未清除"][wiped]) : index ? (exportState===1 ? ("已存 " + savedCount + " 处") : exportState===3 ? "保存失败·重试" : (stickReady ? "保存日志到手机" : "保存日志")) : blue===1 ? "改用有线" : running===1 ? "停止" : running ? "重新连接" : "连接"
                        }
                        MouseArea { id: tap; anchors.fill: parent;
                            enabled: index===0 ? true : index===1 ? libraries!==1 : index===3 ? running!==1 || blue===1 : index===2 ? blue!==1 && running!==1 : running!==1 || step>1
                            onClicked: {
                                if(index===3) root.probe(5);
                                else if(index!==2) root.probe(index ? 2 : blue===1 ? 1 : running===1 ? 3 : 1);
                                else if(sure) { sure=0; root.probe(4) }
                                else sure=1;
                            }
                        }
                    }
                }
            }

            Rectangle {
                id: engLogPage
                objectName: "engLogPage"
                z: 50
                visible: root.engLogOpen
                x: 0; y: 0; width: parent.width; height: 748
                color: "#07131d"
                Text { x: 24; y: 14; font.pixelSize: 26; color: "white"; text: "实时日志（车机内存直出）" }
                Rectangle {
                    objectName: "engLogBack"
                    anchors.right: parent.right; anchors.rightMargin: 20; y: 12; width: 150; height: 40; radius: 10
                    color: "#123340"; border.color: "#1e3e52"; border.width: 1
                    Text { anchors.centerIn: parent; font.pixelSize: 19; color: "#77e4d3"; text: "‹ 返回工程页" }
                    MouseArea { anchors.fill: parent; onClicked: root.engLogOpen = false }
                }
                Text {
                    x: 24; y: 60; width: parent.width-48; wrapMode: Text.WordWrap; font.pixelSize: 16
                    color: stickCount ? "#77e4d3" : "#ffca81"
                    text: stickCount ? ("存储：检测到 " + root.stickCount + " 个位置（U 盘 / MTP 手机），保存时全部写入各自的 SensusCarPlay 文件夹。") : "存储：未检测到手机 MTP / U盘。手机请切到「文件传输(MTP)」模式。"
                }
                Rectangle {
                    x: 24; y: 108; width: parent.width-48; height: 492; radius: 10; color: "#0b1c28"; border.color: "#1e3e52"; border.width: 1
                    Flickable {
                        id: logFlick
                        anchors.fill: parent; anchors.margins: 8
                        contentWidth: width; contentHeight: logText.height
                        flickableDirection: Flickable.VerticalFlick
                        clip: true
                        onContentHeightChanged: contentY = Math.max(0, contentHeight - height)
                        Text {
                            id: logText
                            width: logFlick.width; wrapMode: Text.WrapAnywhere
                            font.pixelSize: 15; color: "#c8e6df"
                            text: root.logTail.length ? root.logTail : "（等待车机日志输出…）"
                        }
                    }
                }
                Text {
                    x: 24; y: 608; width: parent.width-48; wrapMode: Text.WordWrap; font.pixelSize: 16
                    color: (root.exportState===3 || root.exportState===2) ? "#ffca81" : "#77e4d3"
                    text: root.exportState===1 ? ("已写入 " + root.savedCount + " 个存储位置。手机「文件管理」进 SensusCarPlay 文件夹看最新 .txt。") :
                          root.exportState===2 ? "未找到可写存储：手机 USB 用途切到「文件传输/MTP」或插 U 盘后，再点下方保存。" :
                          root.exportState===3 ? "存储位置写入失败：请换 U 盘或重插手机后再试。" :
                          "探测结束会自动写入已挂载的存储；若结束时手机还在配件模式，10 秒后会自动补写一次（手机退回 MTP 即可收到）。"
                }
                Rectangle {
                    objectName: "engLogSave"
                    x: 24; y: 668; width: parent.width-48; height: 68; radius: 12
                    color: saveLogTap.pressed ? "#2b4352" : "#44dec4"
                    Text {
                        anchors.centerIn: parent; font.pixelSize: 21; color: "#07131d"
                        text: stickCount ? ("立即保存日志（写入全部 " + root.stickCount + " 个位置）") : "立即保存日志（未检测到存储，点此检查）"
                    }
                    MouseArea { id: saveLogTap; anchors.fill: parent; enabled: libraries!==1; onClicked: root.probe(2) }
                }
            }
        }

        // The host draws the phone's picture over this, whole screen only.
        Rectangle {
            objectName: "carplay"
            x: Math.floor((parent.width-width)/2); y: tileVideo ? videoY : 0
            width: tileVideo ? videoWidth : parent.width; height: tileVideo ? videoHeight : parent.height
            visible: !!playing && (!!full || !!tileVideo); z: 1; color: "black"
            Text { anchors.centerIn: parent; font.pixelSize: 26; color: "#9db6c4"; text: "等待画面" }
            // As Qt 5.1 has it. It says nothing of a finger that leaves while there are more than maximumTouchPoints,
            // so all of them are let in and the third is left out here.
            MultiPointTouchArea {
                id: finger; objectName: "fingers"
                anchors.fill: parent; enabled: !!full || !!tileVideo
                minimumTouchPoints: 1; maximumTouchPoints: 10
                property var slots: ({})                 // which of the two a touch is
                // One number for one finger: x, y, 1 down and 3 moves, and which of the two it is.
                function tell(points,bits) {
                    for(var i=0;i<points.length;i++) {
                        var p=points[i], id=p.pointId;
                        if(slots[id]===undefined) {
                            var used=0;
                            for(var k in slots) used|=1<<slots[k];
                            if(!bits || used===3) continue;
                            slots[id]=used&1;
                        }
                        var rows=tileVideo ? 484 : 856;
                        var x=Math.max(0,Math.min(touchWide-1,Math.floor(p.x*touchWide/width))), y=Math.max(0,Math.min(rows-1,Math.floor(p.y*rows/height)));
                        root.probe(0x1000000+x+y*1024+bits*0x100000+slots[id]*0x800000);
                        if(!bits) delete slots[id];
                    }
                }
                onPressed: tell(touchPoints,1)
                onUpdated: tell(touchPoints,3)
                onReleased: tell(touchPoints,0)
                onCanceled: tell(touchPoints,0)
            }
        }
        // In the tile the picture is only to be seen: a touch opens the whole screen, nothing else.
        MouseArea { anchors.fill: parent; z: tileVideo ? 0 : 3; enabled: !full && !!nativeHost; onClicked: root.wantsFullScreen() }
    }
    // 磁贴：不画手机画面，改为一张说明卡片，点整张卡片打开全屏。
    Rectangle {
        id: tileCard
        objectName: "tileCard"
        visible: !full && placeWidth > 0 && !tileVideo
        x: placeX; y: placeY; width: placeWidth || root.width; height: placeHeight || root.height
        color: "transparent"
        Rectangle {
            id: tileSurface
            objectName: "tileSurface"
            anchors.fill: parent; radius: 22
            gradient: Gradient {
                GradientStop { position: 0.0; color: "#10283A" }
                GradientStop { position: 1.0; color: "#0A1A27" }
            }
            border.color: "#1E3E52"; border.width: 2
            clip: true
            Image {
                objectName: "tileIcon"
                source: "../tile.png"
                visible: root.banner < 1
                x: 56; y: 42; width: 84; height: 84; sourceSize: Qt.size(84, 84); smooth: true
            }
            Rectangle { visible: root.banner < 1; x: 152; y: 48; width: 12; height: 12; radius: 6; color: tileBad ? "#FFC46B" : "#6FE38F" }
            Text {
                visible: root.banner < 1
                x: 172; y: 24; font.pixelSize: 34; font.bold: true; color: "#FFFFFF"; text: "CarPlay+"
            }
            Text {
                x: 154; y: root.banner > 0 ? 28 : 88; font.pixelSize: 24; color: tileBad ? "#FFA08C" : "#63D97E"; text: tileStatus
            }
            Text {
                x: 56; y: root.banner > 0 ? 72 : 152; width: parent.width - 112; font.pixelSize: 24; color: "#B9CAD6"
                elide: Text.ElideRight; text: tileDesc
            }
            Rectangle {
                objectName: "tileOpen"
                x: 40; y: parent.height - 98; width: parent.width - 80; height: 64; radius: 16; color: "#63D97E"
                Text {
                    anchors.centerIn: parent; font.pixelSize: 26; font.bold: true; color: "#04121C"; text: tileButton
                }
            }
        }
    }
}
