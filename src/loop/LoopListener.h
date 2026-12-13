#pragma once
// Observer interface: anything that must react to the loop implements this
// and registers with the LoopManager (Journal, Cast, Game...).

class LoopListener {
public:
    virtual ~LoopListener() = default;

    virtual void OnMarkerDropped(int /*loop*/) {}   // 11:10, the marker leaves his hand
    virtual void OnFreeze(int /*loop*/) {}          // the world stops
    virtual void OnLoopReset(int /*newLoop*/) {}    // back to 11:00, everything restarts
};
