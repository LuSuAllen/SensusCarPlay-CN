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
    // CarPlay without a cable: 1 it works, 2 it is over, 3 it broke off. How far it came over Bluetooth;
    // the car's hotspot: 1 ready, 2 not told, 3 it does not go on; knocks: 1 our answer is lost, 2 the phone got through;
    // far: 1 a guest of the hotspot answers the radio, 2 the iPhone was found there, 4 it agreed to connect
    property int blue: 0
    property int blueStep: 0
    property int blueError: 0
    property int hotspot: 0
    property int knocks: 0
    property int far: 0
    property string blueGuide: "Wireless test: "+(blue===1 ?
        (now ? (mainPictures ? "it works, CarPlay runs without a cable." : "the iPhone is connected, waiting for the picture.") : live ? "the iPhone disconnected. It may come again." : joined ? "the iPhone has reached us over Wi-Fi. Unlock it and allow CarPlay." :
         blueStep<2 ? "starting." : blueStep===2 ? "on the iPhone turn Bluetooth off and on. If nothing happens in a minute, remove the car there and pair it again." :
         blueStep<7 ? "the iPhone is talking to us. Please wait." :
         blueStep===7 ? (hotspot===2 || hotspot===3 ? "please open the car’s Wi-Fi hotspot settings and turn the hotspot on." : "the iPhone wants the Wi-Fi, getting the car’s hotspot ready.") :
         far>=4 ? "the iPhone agreed to connect. Unlock it and wait." : far>=2 ? "the iPhone was found on the hotspot, asking it to connect." : "check that the iPhone is on the car’s hotspot, then wait.") :
        (mainPictures ? "success, CarPlay ran without a cable." : live ? "the iPhone connected, but no picture came." : joined ? "the iPhone reached us over Wi-Fi, but did not finish." :
         blue===3 ? "it stopped unexpectedly." :
         blueStep<2 ? "the car did not let us in, error "+blueError+"." : blueStep===2 ? "the iPhone did not come." :
         blueStep<5 ? "the iPhone came, but did not accept us." : blueStep===5 ? "the iPhone accepted us, but not the signature." :
         blueStep===6 ? "the iPhone accepted us, but did not ask for CarPlay." : blueStep===7 ? "the car did not give us its hotspot." :
         knocks===1 ? "the iPhone called us over Wi-Fi, but our answer did not get back." : far>=4 ? "the iPhone agreed to connect, but did not reach us." : far>=2 ? "the iPhone was found on the hotspot, but did not agree to connect." : far===1 ? "a device on the hotspot answered, but no iPhone with CarPlay." : "nothing on the hotspot answered the radio.")+(exported===1 ? " The report is on the USB stick." : " Save the report to a USB stick."))
    Timer { running: !!sure; interval: 5000; onTriggered: sure=0 }
    onRunningChanged: sure=0
    signal wantsFullScreen()
    signal probe(int what)
    property bool over: running>1
    property string guide: running===4 ? "The receiver did not start." :
        running===3 ? "The receiver stopped unexpectedly. Save the report to a USB stick." :
        running===2 ? (problem ? "The receiver could not begin." : live ? "Disconnected." : joined ? "The iPhone joined but did not finish connecting." : phone ? "The iPhone was found but did not connect." : "The car did not see the iPhone.")+(exported===1 ? " The report is on the USB stick." : " Save the report to a USB stick.") :
        running===1 ? (saving ? "Saving the report and files for analysis. Do not remove the USB stick." : step<2 ? "Preparing the receiver. Do not plug in the iPhone yet." :
                       now ? (mainError ? "iPhone connected, but the centre picture does not work. Stop and save the report." : "iPhone connected.") :
                       live ? "The iPhone disconnected. Plug it in again or stop the receiver." :
                       joined ? "The iPhone is connecting. Unlock it and allow CarPlay." :
                       phone ? "Calling the iPhone. Unlock it and allow CarPlay." :
                               "Now unlock the iPhone and plug it in with a cable.") :
        "Unplug the iPhone, then tap Connect."
    // 0 waiting, 1 good, 2 bad
    function none(text) { return over ? text : "waiting" }
    function row(name,good,bad,yes,no) { return [name, good ? yes : bad ? no : none("not reached"), good ? 1 : bad ? 2 : 0] }
    property var rows: [
        row("Car firewall", wall===1, wall, "open", "error "+(wall&65535)),
        row("Our receiver", shownToPhone===1, shownToPhone || problem, "announced", "error "+(problem || (shownToPhone&65535))),
        row("iPhone", asked>=200 && asked<300, asked, "accepted the call", asked===1 ? "no answer" : "refused: "+asked),
        row("Connection to us", joined, false, "yes", ""),
        row("Pairing", verified===1, verified===2 || paired===2, "done", "rejected"),
        row("Apple authorisation", chip>0 && chip<65536, chip>=65536, "signed", "chip did not sign"),
        row("Sound", sounded, false, soundKind===1 ? "music" : soundKind===2 ? "speech" : "received", ""),
        row("Centre picture", mainPictures && !mainError, mainError, mainWidth+" × "+mainHeight+"   •   "+mainPictures, "error "+mainError),
        row("Driver display map", mapDrawn && !mapDecoder && !mapDisplay, mapDecoder || mapDisplay, "drawn   •   "+mapDrawn, mapDisplay ? "display error "+mapDisplay : "decoder error "+(mapDecoder&65535))
    ]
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
            text: running===1 ? Math.floor(ms/1000)+" s" : "0.14.4"
        }
        Text {
            id: help
            x: 28; anchors.top: title.bottom; anchors.topMargin: 16; width: parent.width-56
            wrapMode: Text.WordWrap; font.pixelSize: 26; color: running===3 || running===4 ? "#ffca81" : "#77e4d3"
            text: full || !nativeHost || running || blue ? (blue ? blueGuide : guide) : "Tap to open full screen."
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
            text: "Based on LIVI by Lasse Heitgres (https://github.com/f-io/LIVI). GPL-3.0, no warranty."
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
                        text: index===3 ? (blue===1 ? "Stop test" : "Wireless test") : index===2 ? (sure ? "Really delete?" : ["Clear data","Data deleted","Not all deleted"][wiped]) : index ? ["Save to USB","Saved to USB","No USB stick","Save failed"][exported] : blue===1 ? "Use cable" : running===1 ? "Stop" : running ? "Reconnect" : "Connect"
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
        // The host draws the phone's picture over this.
        Rectangle {
            objectName: "carplay"
            anchors.fill: parent; visible: !!playing; color: full ? "black" : "#07131d"
            Text { anchors.centerIn: parent; font.pixelSize: 26; color: "#9db6c4"; text: "Waiting for the picture" }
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
}
