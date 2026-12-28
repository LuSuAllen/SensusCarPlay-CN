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
    // 无线 CarPlay：1 测试中，2 已结束，3 意外中断。blueStep：走到第几步；hotspot：1 已就绪，2 没被告知，3 打不开；
    // knocks：1 我们的应答丢了，2 手机连进来了；far：1 热点上有设备应答车机，2 在热点上找到了 iPhone，4 它同意连接
    property int blue: 0
    property int blueStep: 0
    property int blueError: 0
    property int hotspot: 0
    property int knocks: 0
    property int far: 0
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
    // 磁贴卡片上的状态文字
    property bool tileBad: blue===3 || running===3 || running===4 || (blue!==1 && running===2 && problem!==0)
    property string tileStatus: blue===1 ? "无线测试中" :
        running===1 ? (now ? "CarPlay 已连接" : saving ? "正在保存日志" : "连接中") :
        running===2 ? (live ? "已断开" : "接收器已停止") : running===3 || running===4 ? "接收器异常" : "等待连接"
    property string tileDesc: blue===1 ? "正在测试无线 CarPlay，可进入全屏停止测试并改用有线连接。" :
        running===1 ? (now ? "中控画面正在运行，点下方卡片可切回全屏。" : saving ? "正在把日志保存到 U 盘，请勿拔出。" : "正在连接，请解锁 iPhone 并允许 CarPlay。") :
        running===2 ? "请重新插线，再点下方卡片打开全屏进行连接。" :
        running===3 || running===4 ? "接收器异常，点下方卡片进入全屏查看并保存日志。" :
        "点下方卡片打开全屏，开始有线 CarPlay。"
    property string tileButton: running===1 && now ? "继续 CarPlay  ›" : "打开全屏  ›"
    Rectangle {
        id: pane
        visible: activePane || !nativeHost
        x: placeX; y: placeY
        width: placeWidth || root.width; height: placeHeight || root.height
        color: "#07131d"; clip: true
        Text {
            id: title
            x: 28; y: 24; font.pixelSize: 32; color: "white"; text: "SensusCarPlay"
        }
        Text {
            anchors.right: parent.right; anchors.rightMargin: 28; anchors.baseline: title.baseline
            font.pixelSize: 22; color: "#9db6c4"
            text: running===1 ? Math.floor(ms/1000)+" 秒" : "0.14.5"
        }
        Text {
            id: help
            x: 28; anchors.top: title.bottom; anchors.topMargin: 16; width: parent.width-56
            wrapMode: Text.WordWrap; font.pixelSize: 26; color: running===3 || running===4 ? "#ffca81" : "#77e4d3"
            text: full || !nativeHost || running || blue ? (blue ? blueGuide : guide) : "点按打开全屏。"
        }
        Column {
            visible: !!full || !nativeHost
            x: 28; anchors.top: help.bottom; anchors.topMargin: 22; width: parent.width-56
            Repeater {
                model: 9
                Item {
                    width: parent.width; height: 54
                    Rectangle { width: parent.width; height: 1; color: "#1d3444" }
                    Text { anchors.verticalCenter: parent.verticalCenter; font.pixelSize: 25; color: "white"; text: rows[index][0] }
                    Text {
                        objectName: "row"+index
                        anchors.verticalCenter: parent.verticalCenter; anchors.right: parent.right; font.pixelSize: 25
                        color: ["#9db6c4","#44dec4","#ffca81"][rows[index][2]]; text: rows[index][1]
                    }
                }
            }
        }
        Text {
            visible: !!full || !nativeHost
            anchors.bottom: parent.bottom; anchors.bottomMargin: 124; x: 28; width: parent.width-56
            wrapMode: Text.WordWrap; font.pixelSize: 17; color: "#7f98a6"
            text: "基于 Lasse Heitgres 的 LIVI（https://github.com/f-io/LIVI），GPL-3.0，不提供任何担保。"
        }
        Row {
            visible: !!full || !nativeHost
            anchors.bottom: parent.bottom; anchors.bottomMargin: 34; x: 28; spacing: 12
            Repeater {
                model: 4
                Rectangle {
                    objectName: "button"+index
                    width: (pane.width-92)/4; height: 80; radius: 12
                    color: !tap.enabled ? "#2b4352" : index===3 ? "#8fc7ff" : index===2 ? (sure ? "#ff9b8a" : "#9db6c4") : index ? "#ffe494" : "#44dec4"
                    Text {
                        anchors.centerIn: parent; font.pixelSize: 21; color: tap.enabled ? "#07131d" : "#9db6c4"
                        text: index===3 ? (blue===1 ? "停止测试" : "无线测试") : index===2 ? (sure ? "确认清除？" : ["清除数据","数据已清除","部分未清除"][wiped]) : index ? ["保存到 U 盘","已保存","无 U 盘","保存失败"][exported] : blue===1 ? "改用有线" : running===1 ? "停止" : running ? "重新连接" : "连接"
                    }
                    MouseArea { id: tap; anchors.fill: parent; 
                        enabled: index===0 || index===1 ? true : index===3 ? running!==1 || blue===1 : index===2 ? blue!==1 && running!==1 : running!==1 || step>1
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
        // The host draws the phone's picture over this, whole screen only.
        Rectangle {
            objectName: "carplay"
            anchors.fill: parent; visible: !!playing && !!full; color: "black"
            Text { anchors.centerIn: parent; font.pixelSize: 26; color: "#9db6c4"; text: "等待画面" }
            MouseArea {
                id: finger
                anchors.fill: parent; enabled: !!full; preventStealing: true
                // One number: x, y, 1 the finger is down, 2 it moves
                function tell(m,bits) {
                    var x=Math.max(0,Math.min(747,Math.floor(m.x*748/width))), y=Math.max(0,Math.min(855,Math.floor(m.y*856/height)));
                    root.probe(0x1000000+x+y*1024+bits*0x100000);
                }
                property int lastX: 0
                property int lastY: 0
                onPressed: { lastX=mouse.x; lastY=mouse.y; tell(mouse,1) }
                onPositionChanged: { lastX=mouse.x; lastY=mouse.y; tell(mouse,3) }
                onReleased: tell(mouse,0)
                onCanceled: tell({x:lastX,y:lastY},0)
            }
        }
        // In the tile the picture is only to be seen: a touch opens the whole screen, nothing else.
        MouseArea { anchors.fill: parent; enabled: !full && !!nativeHost; onClicked: root.wantsFullScreen() }
    }
    // 磁贴：不画手机画面，改为一张说明卡片，点整张卡片打开全屏。
    Rectangle {
        id: tileCard
        objectName: "tileCard"
        visible: !full && placeWidth > 0
        x: placeX; y: placeY; width: placeWidth || root.width; height: placeHeight || root.height
        color: "transparent"
        Rectangle {
            id: tileSurface
            objectName: "tileSurface"
            anchors.fill: parent; radius: 20
            color: "#0B1B29"; border.color: "#1D3A4C"; border.width: 2
            clip: true
            Image {
                objectName: "tileIcon"
                source: "../tile.png"
                x: 56; y: 42; width: 78; height: 78; sourceSize: Qt.size(78, 78); smooth: true
            }
            Rectangle { x: 148; y: 48; width: 12; height: 12; radius: 6; color: tileBad ? "#FFC46B" : "#6FE38F" }
            Text {
                x: 168; y: 26; font.pixelSize: 34; font.bold: true; color: "#FFFFFF"; text: "SensusCarPlay"
            }
            Text {
                x: 150; y: 88; font.pixelSize: 24; color: tileBad ? "#FFA08C" : "#63D97E"; text: tileStatus
            }
            Text {
                x: 56; y: 150; width: parent.width - 112; font.pixelSize: 24; color: "#B9CAD6"
                elide: Text.ElideRight; text: tileDesc
            }
            Rectangle {
                objectName: "tileOpen"
                x: 40; y: parent.height - 98; width: parent.width - 80; height: 64; radius: 14; color: "#63D97E"
                Text {
                    anchors.centerIn: parent; font.pixelSize: 26; font.bold: true; color: "#04121C"; text: tileButton
                }
            }
        }
    }
}
