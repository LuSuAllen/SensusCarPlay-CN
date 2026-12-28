#pragma once
// When the car is asked for the whole screen. It may lose such a request while it is busy (seen in the car: at times only
// the second one worked), so it is asked again until it is done. Not after Home, or nobody could leave the app.
struct FullScreen {
    enum : unsigned { Opened=8, Touched=5, First=500, Again=2000, Longest=6000 };
    unsigned left=0,at=0,asked=0,moveAt=0; bool moving=false;
    // The app has come up in its tile
    void opened(unsigned now) { left=Opened; at=now+First; asked=0; }
    void touched(unsigned now) { left=Touched; at=now; asked=0; }
    void there() { left=0; }                              // or gone from the screen
    // The car begins to move the app, and has done so. It does not always say the second.
    void begins(unsigned now) { moving=true; moveAt=now; }
    void ends() { moving=false; }
    bool stuck(unsigned now) { if(!moving || now-moveAt<Longest) return false; moving=false; return true; }
    bool ask(unsigned now) {
        if(!left || moving || (int)(now-at)<0) return false;
        --left; ++asked; at=now+Again;
        return true;
    }
};
