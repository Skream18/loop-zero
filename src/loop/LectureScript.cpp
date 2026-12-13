#include "loop/LectureScript.h"

namespace {
const char* Prof = "The Professor";
const char* Abdur = "Abdur Rehman";
const char* Sami = "Sami Munir";
const char* Fahad = "Fahad Ahmed";
} // namespace

LectureScript::LectureScript()
{
    lines_ = {
        {0.08f, 5.0f, Prof, "Good morning, class. Every object that is created must one day be destroyed."},
        {0.22f, 4.0f, Prof, "Write that down. It will be on the exam."},
        {0.45f, 3.5f, Abdur, "Sir, does that include this lecture?"},
        {0.55f, 3.5f, Prof, "Especially this lecture, Abdur."},
        {1.00f, 5.0f, Prof, "Today: the life of an object. It begins with a constructor."},
        {1.30f, 5.0f, Prof, "The constructor runs once, when the object is born. It sets everything up."},
        {1.90f, 4.0f, Sami, "Sir, can a constructor run twice for the same object?"},
        {2.02f, 5.0f, Prof, "No, Sami. Once. Unless... no. Once."},
        {2.60f, 5.0f, Prof, "Encapsulation. An object keeps its data private, locked away behind its methods."},
        {3.10f, 4.0f, Abdur, "Like Fahad keeps his tea private."},
        {3.25f, 3.0f, Fahad, "...It's chai. And yes."},
        {3.80f, 5.0f, Prof, "Inheritance. A child class gets everything its parent has. Habits included."},
        {4.60f, 5.0f, Prof, "Polymorphism. One call, many behaviours. The same thing acts differently."},
        {5.40f, 5.0f, Prof, "Now. References. As long as something holds a reference to an object..."},
        {5.60f, 5.0f, Prof, "...that object cannot be destroyed. It just... stays."},
        {6.30f, 4.0f, Sami, "So if nothing ever lets go, it lives forever?"},
        {6.45f, 4.5f, Prof, "Forever, Sami. Stuck. Repeating."},
        {7.20f, 5.0f, Prof, "Which brings us to the most important function of all. The destructor."},
        {7.80f, 5.0f, Prof, "The destructor is called when an object's time is over. It releases what it held."},
        {8.50f, 4.0f, Abdur, "Sir, what time is it? My phone says eleven-oh-eight. Again."},
        {8.62f, 3.5f, Prof, "Focus, Abdur."},
        {9.20f, 5.0f, Prof, "So, when the destructor is finally called, everything the object held is..."},
        {9.70f, 3.0f, Prof, "...released."},
    };
}

const ScriptLine* LectureScript::LineAt(float minute) const
{
    const ScriptLine* current = nullptr;
    for (const ScriptLine& line : lines_) {
        if (minute >= line.minute && minute < line.minute + line.seconds / 60.0f) current = &line;
    }
    return current;
}
