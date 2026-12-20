#include "areas/Crowd.h"

#include "raymath.h"

#include <algorithm>
#include <cmath>
#include <random>

namespace {

// ------------------------------------------------------------------- looks
template <typename T>
const T& Pick(std::mt19937& rng, const std::vector<T>& v)
{
    return v[std::uniform_int_distribution<size_t>(0, v.size() - 1)(rng)];
}

Color Lighter(Color c)
{
    auto f = [](unsigned char v) { return static_cast<unsigned char>(std::min(255, v + 24)); };
    return {f(c.r), f(c.g), f(c.b), c.a};
}

float Chance(std::mt19937& rng) { return std::uniform_real_distribution<float>(0.0f, 1.0f)(rng); }

Appearance MakeLook(Kind kind, unsigned seed)
{
    std::mt19937 rng(seed);
    const std::vector<Color> skins{{198, 152, 122, 255}, {186, 140, 110, 255}, {172, 124, 96, 255}, {206, 162, 132, 255}, {158, 112, 86, 255}};
    const std::vector<Color> hairs{{26, 21, 19, 255}, {44, 32, 26, 255}, {70, 50, 34, 255}, {18, 16, 16, 255}};
    const std::vector<Color> shirts{{70, 110, 150, 255}, {176, 60, 60, 255}, {60, 120, 90, 255}, {230, 230, 224, 255},
                                    {44, 44, 52, 255},   {150, 110, 70, 255}, {110, 82, 140, 255}, {214, 186, 96, 255},
                                    {120, 150, 170, 255}, {90, 96, 60, 255}};
    const std::vector<Color> pants{{52, 82, 130, 255}, {30, 30, 34, 255}, {150, 130, 100, 255}, {90, 92, 98, 255}, {60, 70, 100, 255}};
    const std::vector<Color> shoes{{232, 230, 222, 255}, {40, 36, 34, 255}, {96, 60, 38, 255}};
    const std::vector<Color> caps{{92, 98, 76, 255}, {40, 52, 90, 255}, {150, 50, 50, 255}, {60, 60, 64, 255}, {210, 200, 180, 255}};

    Appearance a;
    a.skin = Pick(rng, skins);
    a.hairColor = Pick(rng, hairs);
    a.height = 0.95f + Chance(rng) * 0.11f;
    a.shoulderWidth = 0.96f + Chance(rng) * 0.1f;
    a.shoes = Pick(rng, shoes);
    a.soles = {236, 234, 228, 255};
    const float hair = Chance(rng);
    a.hair = hair < 0.4f ? HairStyle::Curly : hair < 0.6f ? HairStyle::CurlyFull : HairStyle::Cap;
    a.capColor = Pick(rng, caps);
    a.stubble = Chance(rng) < 0.2f;
    a.beard = Chance(rng) < 0.3f;
    a.moustache = Chance(rng) < 0.15f;
    a.glasses = Chance(rng) < 0.15f;

    const float t = Chance(rng);
    a.top = t < 0.45f ? Top::ButtonShirt : Top::Polo;
    a.sleeves = a.top == Top::Polo ? Sleeves::Short : (Chance(rng) < 0.6f ? Sleeves::Rolled : Sleeves::Long);
    a.shirt = Pick(rng, shirts);
    a.trim = Lighter(a.shirt);   // cuffs: a touch lighter
    a.pants = Pick(rng, pants);
    a.belt = a.top == Top::ButtonShirt;
    a.watchLeft = Chance(rng) < 0.3f;

    switch (kind) {
    case Kind::Cricketer:
    case Kind::Basketballer:
    case Kind::Footballer: {
        const std::vector<Color> kit{{200, 50, 50, 255}, {40, 90, 170, 255}, {240, 200, 40, 255}, {40, 150, 90, 255}, {236, 236, 232, 255}};
        a.top = Top::Polo;
        a.sleeves = Sleeves::Short;
        a.shirt = Pick(rng, kit);
        a.trim = a.shirt;
        a.pants = kind == Kind::Cricketer ? Color{236, 236, 232, 255} : Color{30, 30, 36, 255};
        a.belt = false;
        a.shoes = {236, 236, 232, 255};
        break;
    }
    case Kind::Groundskeeper:
        a.top = Top::Polo;
        a.sleeves = Sleeves::Long;
        a.shirt = {120, 130, 86, 255};
        a.pants = {96, 84, 66, 255};
        a.hair = HairStyle::Cap;
        a.capColor = {170, 156, 120, 255};
        a.moustache = true;
        break;
    case Kind::Staff:
        a.top = Top::ButtonShirt;
        a.sleeves = Sleeves::Long;
        a.shirt = {232, 232, 226, 255};
        a.trim = a.shirt;
        a.pants = {40, 42, 52, 255};
        a.belt = true;
        a.hair = HairStyle::Curly;
        break;
    case Kind::Janitor:   // the hi-vis vest and beanie from the basement photo
        a.top = Top::Polo;
        a.sleeves = Sleeves::Long;
        a.shirt = {190, 216, 46, 255};
        a.trim = {120, 100, 80, 255};
        a.pants = {170, 142, 100, 255};
        a.hair = HairStyle::Cap;
        a.capColor = {92, 58, 40, 255};
        a.moustache = true;
        a.beard = false;
        break;
    case Kind::Guard:
        a.top = Top::Polo;
        a.sleeves = Sleeves::Short;
        a.shirt = {42, 52, 74, 255};
        a.pants = {36, 42, 56, 255};
        a.hair = HairStyle::Cap;
        a.capColor = {36, 44, 66, 255};
        a.moustache = true;
        a.shoes = {30, 28, 28, 255};
        break;
    case Kind::Driver:
        a.top = Top::ButtonShirt;
        a.sleeves = Sleeves::Rolled;
        a.shirt = {206, 200, 186, 255};
        a.trim = a.shirt;
        a.pants = {62, 58, 54, 255};
        a.moustache = true;
        a.hair = HairStyle::CurlyFull;
        break;
    case Kind::Elder:
        a.top = Top::Blazer;
        a.sleeves = Sleeves::Long;
        a.shirt = {110, 100, 92, 255};
        a.trim = {236, 236, 232, 255};
        a.pants = {50, 46, 44, 255};
        a.hair = HairStyle::ShortGrey;
        a.hairColor = {186, 184, 178, 255};
        a.glasses = true;
        a.beard = true;
        a.shoes = {32, 27, 25, 255};
        break;
    case Kind::Teacher:
        a.top = Top::Blazer;
        a.sleeves = Sleeves::Long;
        a.shirt = {54, 66, 92, 255};
        a.trim = {236, 236, 232, 255};
        a.pants = {44, 46, 56, 255};
        a.hair = HairStyle::Curly;
        a.glasses = true;
        a.beard = true;
        break;
    case Kind::CanteenStaff:
        a.top = Top::Polo;
        a.sleeves = Sleeves::Rolled;
        a.shirt = {236, 232, 220, 255};
        a.pants = {70, 60, 52, 255};
        a.hair = HairStyle::Cap;
        a.capColor = {240, 240, 236, 255};
        a.moustache = true;
        break;
    case Kind::Librarian:
    case Kind::Student:
        break;
    }
    return a;
}

// ---------------------------------------------------------------- personas
using Topic = Pedestrian::Topic;
using Persona = Pedestrian::Persona;

const Persona& PersonaFor(Kind kind)
{
    static const Persona student{
        "Student", "Oh, hey. Are you late for the assignment submission too?",
        {{"Which way is the main gate?", "Past the bus stand, then straight along the road. You can't miss the blue-and-white kerbs.", "", "", false},
         {"Anything good at the cafeteria?", "The samosas run out by noon. The chai never does, obviously.", "", "", false},
         {"Does today feel strange to you?", "Strange? It's eleven-something. It's always eleven-something lately. I've stopped checking my phone.",
          "area-student-time", "A student outside says it's \"always eleven-something lately\". It isn't only the classroom.", true}}};
    static const Persona cricketer{
        "Cricket player", "Watch out, the ball comes flying from nowhere out here!",
        {{"Who's winning?", "Nobody's counting. We've been playing since morning... or was that yesterday?", "", "", false},
         {"Can I join in?", "Come back with your own bat and we'll talk.", "", "", false},
         {"What's the white cover on the pitch?", "The groundsman's pride. He only takes it off if there's no chance of rain, which is never.", "", "", false}}};
    static const Persona groundskeeper{
        "Groundskeeper", "Mind the pitch. Eleven years I've been rolling that strip.",
        {{"Why is the field so dry?", "Winter. It greens up in spring. Every year it's the same, and every year they ask.", "", "", false},
         {"What's under that white sheet?", "The pitch. Please don't step on it.", "", "", false},
         {"Do you ever lose track of time out here?", "Funny you say that. The sun hasn't moved from that spot in what feels like hours.",
          "area-groundskeeper-sun", "The groundskeeper says the sun hasn't moved from the same spot for hours. The loop reaches outside the classroom.", true}}};
    static const Persona basketballer{
        "Basketball player", "Want to shoot some hoops? We need one more.",
        {{"Whose court is this?", "Ours until the next match. The sports office books it.", "", "", false},
         {"What are they building behind the court?", "Another block. They've been \"finishing it next semester\" for three years.", "", "", false},
         {"How's the game going?", "Tied. Again.", "", "", false}}};
    static const Persona footballer{
        "Futsal player", "Futsal is in the cage tonight. Keep clear of the net!",
        {{"Is there a league?", "Inter-department. Computing always loses in the final. We're due.", "", "", false},
         {"Can I book the cage?", "Ask at the sports office, in the cream building. Bring your student card.", "", "", false},
         {"Who's the best player?", "The one who isn't talking right now.", "", "", false}}};
    static const Persona staff{
        "Sports office", "The sports office is open until five. What can I do for you?",
        {{"How do I join a team?", "Register at the desk with your student card. Trials are on Mondays.", "", "", false},
         {"What's the fitness center like?", "Treadmills, weights, and an AC that only works when it feels like it.", "", "", false},
         {"Is anything odd going on today?", "Only that the same notice has been on the board all week. I keep taking it down.", "", "", false}}};
    static const Persona janitor{
        "Janitorial staff", "Careful, the floor's wet. Walk on the dry side, please.",
        {{"Where am I?", "Basement of Block III. Classrooms down this side, labs round the corner, and the art studio below.", "", "", false},
         {"Long shift?", "Since six. Same floor, same mop. A man gets used to it.", "", "", false},
         {"Has anyone been acting strange lately?", "Strange? The professors keep saying the same lines to the same faces. I just mop and don't ask.",
          "area-janitor-loop", "The janitor has noticed the professors repeating themselves. He mops and doesn't ask.", true}}};
    static const Persona guard{
        "Security guard", "Good morning. Please keep to the path.",
        {{"Where do the buses leave from?", "The stand across the road. White buses, blue stripes, you can't miss them.", "", "", false},
         {"Is the gate open?", "Until six. After that you need a pass.", "", "", false},
         {"Seen anything unusual?", "A lot of people walking in circles. Last term it was worse.", "", "", false}}};
    static const Persona driver{
        "Bus driver", "Route twelve leaves when it fills up. Not before.",
        {{"Where does route twelve go?", "Down to the city and back. Same route for nine years.", "", "", false},
         {"What time does it leave?", "When the last student sits down. Not a minute earlier.", "", "", false},
         {"Does it ever feel like the day repeats?", "Every day repeats on this route, my friend. That's the job.", "", "", false}}};
    static const Persona elder{
        "Senior faculty", "Ah, a student. Shouldn't you be in class?",
        {{"Which department is this?", "Block three: Humanities, Management Sciences, Biosciences. And the art studio in the basement.", "", "", false},
         {"Do you know the OOP professor?", "A quiet man. Retiring soon. He's given nearly five thousand lectures and never missed one.",
          "area-elder-lectures", "A senior teacher says the OOP professor has given nearly five thousand lectures. That matches the register in his drawer.", true},
         {"Any advice for exams?", "Read the question. Then read it again. Then, if you still have time, read it once more.", "", "", false}}};
    static const Persona teacher{
        "Lecturer", "Yes? You may sit at the back, if you are quiet.",
        {{"What are you teaching today?", "Pointers. Half the class is lost, the other half is pretending.", "", "", false},
         {"Can I get extra marks?", "You can get extra homework.", "", "", false},
         {"Any advice, sir?", "Start the assignment on the day you get it. Nobody has ever tried this.", "", "", false}}};
    static const Persona librarian{
        "Librarian", "Please keep your voice down. How can I help?",
        {{"Where are the programming books?", "The first shelf, nearest the desk. Please put them back where you found them.", "", "", false},
         {"Can I study here?", "Of course. Take any seat with a lamp. And walk, don't run.", "", "", false},
         {"What do you recommend?", "Faiz on a rainy day, Iqbal before an exam.", "", "", false}}};
    static const Persona canteen{
        "Canteen", "Haan ji! Garam samosay, taazi chai! What will it be?",
        {{"What's fresh?", "Samosas, five minutes ago. The biryani is the best on campus, ask anyone.", "", "", false},
         {"How do I order?", "Come to the counter and pick. Put it on your card, no problem.", "", "", false},
         {"How long have you worked here?", "Twenty-two years. I've fed three vice-chancellors and one minister.", "", "", false}}};
    switch (kind) {
    case Kind::Teacher: return teacher;
    case Kind::Librarian: return librarian;
    case Kind::CanteenStaff: return canteen;
    case Kind::Cricketer: return cricketer;
    case Kind::Groundskeeper: return groundskeeper;
    case Kind::Basketballer: return basketballer;
    case Kind::Footballer: return footballer;
    case Kind::Staff: return staff;
    case Kind::Janitor: return janitor;
    case Kind::Guard: return guard;
    case Kind::Driver: return driver;
    case Kind::Elder: return elder;
    default: return student;
    }
}

// Everybody on campus has a Pakistani name of their own. Students take names
// from these lists in order, so nobody shares a name.
const char* kMenNames[] = {
    "Ali Hassan", "Hamza Tariq", "Usman Raza", "Bilal Ahmed", "Zain Malik", "Saad Iqbal", "Omar Farooq", "Danish Khan",
    "Talha Mehmood", "Faisal Nawaz", "Imran Shah", "Rizwan Ali", "Junaid Akhtar", "Kamran Butt", "Waqas Ahmed", "Nabeel Aslam",
    "Shoaib Khan", "Asad Mirza", "Haris Javed", "Mohsin Rafiq", "Adeel Siddiqui", "Haroon Sheikh", "Taimoor Gill", "Shahzaib Abbasi",
    "Arslan Chaudhry", "Fawad Qureshi", "Umair Bhatti", "Zubair Awan", "Salman Yousafzai", "Hassan Baloch", "Daniyal Kiyani",
    "Ahsan Rajput", "Moiz Hashmi", "Rehan Niazi", "Yasir Afridi", "Sheraz Cheema", "Ibrahim Durrani", "Noman Satti", "Wajahat Kazmi",
    "Zeeshan Haider", "Owais Memon", "Murtaza Bukhari"};
const char* kWomenNames[] = {"Ayesha Siddiqa", "Fatima Noor", "Zainab Malik", "Hira Khan", "Maryam Iqbal", "Sana Javed", "Iqra Aslam",
                             "Mahnoor Shah", "Rabia Tariq", "Amna Yousaf", "Laiba Chaudhry", "Noor-ul-Ain Raza", "Kinza Awan",
                             "Areeba Qureshi", "Hafsa Bukhari", "Mehwish Abbasi", "Sidra Batool", "Bushra Rehman"};
const char* kStaffNames[] = {"Chacha Rafiq", "Bashir Khan", "Ghulam Rasool", "Allah Ditta", "Muhammad Aslam", "Nazir Hussain", "Sher Zaman",
                             "Abdul Qayyum", "Karim Bakhsh", "Liaqat Ali", "Mumtaz Gul", "Iftikhar Ahmed", "Ustad Javed", "Sabir Hussain"};
const char* kFacultyNames[] = {"Dr. Tahir Mahmood", "Prof. Anwar Saeed", "Dr. Shahid Latif", "Prof. Khalid Mehboob", "Dr. Pervaiz Akbar", "Dr. Naveed Anjum"};
template <size_t N> constexpr int Len(const char* (&)[N]) { return static_cast<int>(N); }

// What each personality says. Every list is used at random.
struct Voice {
    const char* name;
    std::vector<const char*> hello, news, hit, nearby, car, pass;
    const char* yes;      // "walk with me"
    const char* no;
};

const Voice& VoiceOf(Trait t)
{
    static const Voice voices[6] = {
        {"friendly",
         {"Assalam-o-Alaikum! Kaise ho?", "Hey yaar, good to see you!", "Walaikum Assalam! Come, sit, talk."},
         {"We're all going for chai after class. You should come!", "My cousin's wedding is this weekend. Three functions, zero sleep.",
          "The weather is perfect today. Margalla hills kind of day.", "I saved you a seat in the library yesterday. You never came!",
          "The canteen uncle gave me an extra samosa. Best day of the semester."},
         {"Ouch! It's okay, it's okay... but why?", "Arey yaar! That hurt a little!"},
         {"Oh! Careful, someone could get hurt.", "Arey! Where did that come from?"},
         {"Aram se, bhai! Slow down!", "Careful, there are people here!"},
         {"Assalam-o-Alaikum!", "Hello! All good?", "Chai later?"},
         "Sure, chalo! Lead the way.", "I'd love to, but I'm on duty. Come by later!"},
        {"shy",
         {"Oh... um. Assalam-o-Alaikum.", "H-hi. Did you need something?", "Walaikum Assalam..."},
         {"I, um, presented in class today. My hands are still shaking.", "I like the quiet corner in the library. Please don't tell everyone.",
          "Someone waved at me. I waved back. They were waving at the person behind me.", "I practised ordering biryani in my head for ten minutes.",
          "I write poetry. A little. Please forget I said that."},
         {"Ow... s-sorry. Wait, why am I sorry?", "Ah! P-please don't..."},
         {"Eek!", "W-what was that?!"},
         {"Aah! A car!", "Please don't run me over..."},
         {"...hi.", "Oh, excuse me."},
         "Um... okay. I'll just... follow you.", "S-sorry, I can't leave my place."},
        {"joker",
         {"Boss! The legend himself!", "Assalam-o-Alaikum! Do you have my 500 rupees?", "Oye hoye, look who finally left the classroom!"},
         {"I told sir my dog ate my code. He asked for the Git history.", "My GPA and the temperature in Murree are the same number.",
          "I've been 'five minutes away' since 9 a.m.", "I studied all night. For a FIFA tournament, but still.",
          "They say money can't buy happiness. They've never seen the biryani counter."},
         {"Wah, what a throw! Pakistan Super League wants you!", "Ow! My one good brain cell!"},
         {"Incoming! Was that my degree flying away?", "Missed me! Try again after chai."},
         {"Bhai, is this a car or a cruise missile?!", "Who gave you a licence? Your phuppo?"},
         {"Arre, hero!", "Boss, one selfie!", "Walking like exams aren't next week, huh?"},
         "An adventure? With snacks? I'm in!", "If I leave, who will do nothing here all day?"},
        {"studious",
         {"Assalam-o-Alaikum. Quick, I have a quiz soon.", "Hello. Have you started the assignment?", "Walaikum Assalam. Page 214 is wrong, by the way."},
         {"Polymorphism finally makes sense. One call, many behaviours.", "The midterm is in two weeks. I have a colour-coded plan.",
          "The library has a new data structures book. I may have already reserved it.", "I asked three questions in one lecture. A personal best.",
          "Recursion: see recursion. Sorry. Programmer joke."},
         {"Ow! Do you know the momentum of that thing?", "That was assault by projectile motion!"},
         {"Please! I'm trying to think!", "That trajectory was far too close."},
         {"That is well above the campus speed limit!", "Braking distance! Look it up!"},
         {"Have you done question four?", "Can't stop, revising.", "Quiz in an hour!"},
         "A short break improves memory. Fine, let's go.", "I really can't leave right now. Schedules matter."},
        {"sporty",
         {"Assalam-o-Alaikum, champion!", "Hey! Just finished ten laps.", "Yo! You look like a fast bowler."},
         {"Inter-department trials are on Monday. Computing needs players!", "I bowled a yorker yesterday. The stump is still flying.",
          "Protein shake? No? More for me.", "Babar's cover drive. That's it. That's the news.", "I run to class. Literally. I'm always late."},
         {"Ha! Good arm! Now aim at the stumps, not me!", "Ow! That would have been a wide!"},
         {"Catch! ...oh, I missed it.", "Nice throw! Bad direction!"},
         {"I can outrun that! ...no I can't!", "Whoa! Faster than my run-up!"},
         {"Up for a match later?", "Looking fit!", "Howzat!"},
         "A walk? Let's make it a jog!", "Can't, I'm in the middle of something here."},
        {"grumpy",
         {"What is it?", "Hm. Walaikum Assalam.", "Make it quick."},
         {"The lift is broken. Again.", "They call this chai? This is hot disappointment.", "Too many people. Too much noise. Not enough chairs.",
          "My bus left early. It has never left early. Until today.", "Back in my first semester, the samosas were bigger."},
         {"HEY! I will remember your face!", "Are you serious right now?!"},
         {"Who threw that?! Stop it!", "Can a person have one peaceful minute?"},
         {"Are you blind?! Watch the road!", "Reckless! Somebody take away those keys!"},
         {"Hmph.", "Excuse ME.", "Walk on the left!"},
         "Fine. But only because I was leaving anyway.", "No. I have work to do."}};
    return voices[static_cast<int>(t)];
}

// Small talk between two friends, line by line.
const std::vector<std::vector<const char*>>& ChatTopics()
{
    static const std::vector<std::vector<const char*>> t = {
        {"Did you watch the match last night?", "Yaar, that last over! My heart stopped.", "Shaheen's yorker was unplayable.", "We still need a better middle order."},
        {"Have you finished the OOP assignment?", "Finished? I haven't even started.", "It's due tonight!", "Then tonight is when I start."},
        {"Chai?", "Is that even a question?", "You're paying this time.", "I paid last time! ...Last year counts."},
        {"Sir gave us a surprise quiz.", "No! How did it go?", "I wrote my name perfectly.", "That's two marks at least."},
        {"My ammi sent gajar ka halwa.", "And you're telling me only now?!", "There was some. Past tense.", "This friendship is over."},
        {"Are you going home for Eid?", "Train to Lahore, inshallah.", "Bring back some sweets!", "Only if you send me the notes."},
        {"The bus was so full today.", "I stood all the way from Saddar.", "We should leave earlier.", "We say that every single day."},
        {"What's your plan after graduation?", "Sleep.", "And after that?", "More sleep. Then a startup."}};
    return t;
}

const std::vector<const char*>& LessonLines()
{
    static const std::vector<const char*> l = {"So, class: a pointer is just an address. Like a house number.", "Who can tell me what a destructor does?",
                                               "Phones away, please. Yes, you too.", "This will be in the exam. Write it down.", "Any questions? No? That worries me.",
                                               "Let us look at the next example."};
    return l;
}

template <typename T>
const char* AnyOf(const std::vector<T>& v, std::mt19937& rng) { return v[rng() % v.size()]; }

std::mt19937& TalkRng()
{
    static std::mt19937 rng(2024);
    return rng;
}

} // namespace

// ================================================================ Pedestrian
Pedestrian::Pedestrian(std::string name, const Persona& persona, const Appearance& look, std::vector<Vector3> route, float speed,
                       float yawDeg, Trait trait, bool free, const TextureBank& textures, unsigned seed)
    : NPC(std::move(name), persona.role, look, route.front(), yawDeg, textures, seed), persona_(persona), trait_(trait), free_(free),
      route_(std::move(route)), speed_(speed), faceYaw_(yawDeg)
{
    blendSpeed_ = 7.0f;
    BuildDialogue();
    // Start somewhere in the middle of the day: some walking, some resting.
    if (!free_ && route_.size() > 1) {
        next_ = 1;
        StartActivity(Walk, 1e6f);
    } else {
        StartRest();
        activityLength_ = free_ ? Random(0.3f, 4.0f) : activityLength_;
        activityTime_ = 0.0f;
    }
}

const char* Pedestrian::PersonalityName() const { return VoiceOf(trait_).name; }

const char* Pedestrian::LineWhen(const char* what)
{
    const Voice& v = VoiceOf(trait_);
    const std::string w = what;
    return AnyOf(w == "hit" ? v.hit : w == "car" ? v.car : w == "pass" ? v.pass : v.nearby, TalkRng());
}

// Greeting -> ask something / hear their news / walk together.
void Pedestrian::BuildDialogue()
{
    const Voice& v = VoiceOf(trait_);
    std::mt19937& rng = TalkRng();
    dialogue_ = DialogueTree{};
    DialogueTree& t = dialogue_;
    const int root = t.Add({AnyOf(v.hello, rng), {}});
    const int ask = t.Add({persona_.greeting, {}});
    const size_t first = rng() % v.news.size();
    const int news1 = t.Add({v.news[first], {}});
    const int news2 = t.Add({v.news[(first + 1) % v.news.size()], {}});
    const int yes = t.Add({free_ ? v.yes : v.no, {End("Great.", 1)}});
    const int bye = t.Add({"Okay, see you around then. Allah Hafiz!", {End("Allah Hafiz!", 1)}});

    std::vector<DialogueChoice> questions;
    for (const Topic& topic : persona_.topics) {
        const int answer = t.Add({topic.answer, {Go("Can I ask something else?", ask), End("Shukriya. Allah Hafiz.", 1)}});
        DialogueChoice c = Go(topic.question, answer, 1);
        if (!topic.key.empty()) c = Learn(c, topic.key, topic.journal);
        if (topic.needsLoop2) c = If([](const DialogueContext& ctx) { return ctx.loop >= 2; }, c);
        questions.push_back(c);
    }
    questions.push_back(Go("Never mind.", root));
    t.Edit(ask).choices = questions;
    t.Edit(news1).choices = {Go("Really? What else?", news2, 1), End("Haha. Allah Hafiz!", 1)};
    t.Edit(news2).choices = {Go("Let me ask you something.", ask), End("Take care. Allah Hafiz!", 1)};

    DialogueChoice walk = following_ ? Mark(Go("You can stop following me now.", bye), "npc-stop-follow")
                                     : free_ ? Mark(Go("Walk with me?", yes), "npc-follow") : Go("Walk with me?", yes);
    t.Edit(root).choices = {Go("Can I ask you something?", ask), Go("What's new?", news1, 1), walk, End("Just saying hello. Allah Hafiz!", 1)};
}

void Pedestrian::OnLoopFlag(const std::string& flag)
{
    if (flag == "npc-follow") {
        following_ = true;
        travelling_ = false;
        seat_ = -1;
        path_.clear();
        StartActivity(Pedestrian::Follow, 1e6f);
    } else if (flag == "npc-stop-follow") {
        following_ = false;
    }
}

void Pedestrian::StartRest()
{
    const float roll = Random(0.0f, 1.0f);
    const bool walker = free_ || route_.size() > 1;
    const float length = walker ? Random(1.5f, 5.0f) : Random(5.0f, 11.0f);
    // Studious people check their notes, jokers talk, shy ones keep to themselves.
    const float phone = trait_ == Trait::Shy || trait_ == Trait::Studious ? 0.5f : 0.25f;
    if (roll < phone) StartActivity(Phone, length);
    else StartActivity(Idle, length);
    faceYaw_ = yawDeg_ + Random(-60.0f, 60.0f);
}

bool Pedestrian::ReadyForPlan() const
{
    return free_ && !following_ && !travelling_ && surprise_ <= 0.0f && !talkingToPlayer_ && activityTime_ >= activityLength_;
}

void Pedestrian::Begin(const Plan& plan)
{
    if (activity_ == Sit) {   // step away from the chair first
        const float a = yawDeg_ * DEG2RAD;
        position_.x -= std::sin(a) * 0.5f;
        position_.z -= std::cos(a) * 0.5f;
    }
    visible_ = true;
    plan_ = plan;
    seat_ = plan.seat;
    path_ = plan.path;
    pathAt_ = 0;
    travelling_ = true;
    StartActivity(Walk, 1e6f);
}

void Pedestrian::SetPartner(Vector3 where, float seconds)
{
    partner_ = where;
    StartActivity(Partner, seconds);
}

void Pedestrian::Say(const std::string& text, float seconds)
{
    bubble_ = text;
    bubbleTime_ = seconds;
    Speak(std::min(seconds * 0.6f, 1.8f));
}

void Pedestrian::SetFollowPath(std::vector<Vector3> path, bool hurry)
{
    path_ = std::move(path);
    pathAt_ = 0;
    hurry_ = hurry;
}

bool Pedestrian::WalkPath(float dt, float speed, Pose& p)
{
    while (pathAt_ < path_.size()) {
        if (!WalkTowards(path_[pathAt_], speed, dt, p)) return false;
        ++pathAt_;
    }
    return true;
}

void Pedestrian::Think(float dt)
{
    Pose p = Pose::Standing();

    if (surprise_ > 0.0f) {
        surprise_ -= dt;
        stepBack_ -= dt;
        TurnTowards(std::atan2(-(scare_.x - position_.x), -(scare_.z - position_.z)) * RAD2DEG, dt, 9.0f);
        if (stepBack_ > 0.0f) {   // a few quick steps backwards
            AnimateWalk(p, dt, 1.6f);
            Vector3 away = Vector3Subtract(position_, scare_);
            away.y = 0;
            if (Vector3Length(away) > 0.01f) position_ = Vector3Add(position_, Vector3Scale(Vector3Normalize(away), 1.5f * dt));
        }
        p.arm[0] = p.arm[1] = {85.0f, 22.0f, 0.0f, 85.0f};   // hands up in front
        p.spinePitch = 9.0f;
        p.browRaise = 1.0f;
        p.mouthOpen = 0.7f;
        LookAt(p, scare_, 50.0f, 0.0f);
        target_ = p;
        return;
    }
    if (dodge_ > 0.0f) {   // jump out of a vehicle's way
        dodge_ -= dt;
        AnimateWalk(p, dt, 2.6f);
        position_ = Vector3Add(position_, Vector3Scale(dodgeDir_, 4.6f * dt));
        TurnTowards(std::atan2(-dodgeDir_.x, -dodgeDir_.z) * RAD2DEG, dt, 12.0f);
        p.arm[0] = p.arm[1] = {120.0f, 30.0f, 0.0f, 40.0f};
        p.browRaise = 1.0f;
        p.mouthOpen = 0.8f;
        target_ = p;
        return;
    }

    if (following_) {
        if (activity_ != Pedestrian::Follow) StartActivity(Pedestrian::Follow, 1e6f);
        if (WalkPath(dt, hurry_ ? 4.6f : 2.0f, p)) {
            LookAt(p, playerEye_, 60.0f, 0.3f);
            p.smile = 0.6f;
        }
        target_ = p;
        return;
    }
    if (activity_ == Pedestrian::Follow) StartRest();

    // Friendly people wave from further away; shy ones barely do.
    const float wave = trait_ == Trait::Friendly || trait_ == Trait::Joker ? 6.5f : trait_ == Trait::Shy || trait_ == Trait::Grumpy ? 0.0f : 4.5f;
    if (!greeted_ && wave > 0 && PlayerNear(wave) && (activity_ == Idle || activity_ == Phone || activity_ == Walk) && !travelling_) {
        greeted_ = true;
        StartActivity(Greet, 2.2f);
    }

    if (travelling_) {
        if (WalkPath(dt, speed_, p)) {
            travelling_ = false;
            faceYaw_ = plan_.yawDeg;
            StartActivity(plan_.then, plan_.seconds);
            if (plan_.then == Sit) position_ = plan_.place;
            if (plan_.then == Inside) visible_ = false;
        }
        target_ = p;
        return;
    }
    if (activity_ == Walk) {
        if (WalkTowards(route_[next_], speed_, dt, p)) {
            next_ = (next_ + 1) % route_.size();
            StartRest();
        }
        target_ = p;
        return;
    }

    const float t = time_;
    switch (activity_) {
    case Greet:
        TurnTowards(std::atan2(-(playerEye_.x - position_.x), -(playerEye_.z - position_.z)) * RAD2DEG, dt, 4.0f);
        p.arm[1] = {150.0f + std::sin(t * 9.0f) * 14.0f, 14.0f, 0.0f, 24.0f + std::sin(t * 9.0f) * 16.0f};
        p.smile = 1.0f;
        p.browRaise = 0.6f;
        LookAt(p, playerEye_, 60.0f, 0.3f);
        break;
    case Phone:
        p.arm[1] = {52.0f, 8.0f, -24.0f, 118.0f};
        p.headPitch = -26.0f;
        p.spinePitch = 3.0f;
        p.headYaw = std::sin(t * 0.5f) * 6.0f;
        break;
    case Partner:
        TurnTowards(std::atan2(-(partner_.x - position_.x), -(partner_.z - position_.z)) * RAD2DEG, dt, 6.0f);
        if (speaking_) {
            p.arm[0] = {46.0f + std::sin(t * 3.0f) * 18.0f, 18.0f, 12.0f, 74.0f + std::sin(t * 2.3f) * 16.0f};
            p.arm[1] = {30.0f + std::sin(t * 2.1f) * 14.0f, 14.0f, 0.0f, 60.0f};
        } else {
            p.headPitch = std::sin(t * 2.6f) * 5.0f;   // nodding along
        }
        p.smile = trait_ == Trait::Grumpy ? 0.1f : 0.6f;
        break;
    case Sit:
        TurnTowards(faceYaw_, dt, 12.0f);
        p = Pose::Seated();
        if (trait_ == Trait::Studious || trait_ == Trait::Shy) {   // reading
            p.arm[0] = p.arm[1] = {44.0f, 4.0f, 8.0f, 84.0f};
            p.headPitch = -22.0f;
        } else {
            p.headYaw = std::sin(t * 0.4f + position_.x) * 30.0f;
        }
        break;
    case Inside: break;
    case Wait:   // looks down the road, taps a foot
        TurnTowards(faceYaw_, dt, 3.0f);
        p.headYaw = std::sin(t * 0.35f + position_.z) * 45.0f;
        p.arm[0] = p.arm[1] = {38.0f, 10.0f, 22.0f, 96.0f};     // arms folded
        p.leg[1].hip = std::max(0.0f, std::sin(t * 6.0f)) * 6.0f;
        break;
    case Teach:
        TurnTowards(faceYaw_ + std::sin(t * 0.3f) * 25.0f, dt, 2.0f);
        p.arm[1] = {60.0f + std::sin(t * 1.7f) * 25.0f, 20.0f, 0.0f, 50.0f};
        break;
    default:   // Idle: shift weight, look about
        TurnTowards(faceYaw_, dt, 1.2f);
        p.spineRoll = std::sin(t * 0.7f) * 2.0f;
        p.headYaw = std::sin(t * 0.45f + position_.x) * 28.0f;
        p.arm[0].pitch = std::sin(t * 0.8f) * 4.0f;
        if (trait_ == Trait::Sporty) p.leg[0].hip = std::sin(t * 3.0f) * 10.0f;   // warming up
        break;
    }
    // Notice you when you stand close.
    if (activity_ != Greet && activity_ != Partner && activity_ != Teach && PlayerNear(2.6f)) {
        LookAt(p, playerEye_, 60.0f, activity_ == Sit ? 0.0f : 0.25f);
        if (trait_ != Trait::Grumpy) p.smile = std::max(p.smile, 0.3f);
    }
    if (speaking_) p.mouthOpen = Talk(t);

    if (ActivityFinished() && !free_) {
        if (activity_ == Teach) StartActivity(Teach, Random(5.0f, 9.0f));
        else if (route_.size() > 1) StartActivity(Walk, 1e6f);
        else StartRest();
    }
    target_ = p;
}

void Pedestrian::React(Vector3 from, bool hit)
{
    if (activity_ == Inside) return;
    scare_ = from;
    surprise_ = hit ? 2.6f : 1.7f;
    stepBack_ = activity_ == Sit ? 0.0f : hit ? 0.9f : 0.6f;
    greeted_ = true;
    if (hit) Startle(0.9f);   // cartoon flailing first
    if (free_ && !following_) {   // whatever they were doing, they get up and think again
        travelling_ = false;
        seat_ = -1;
        StartActivity(Idle, 1.0f);
    }
}

void Pedestrian::Dodge(Vector3 direction)
{
    if (dodge_ > 0.0f || activity_ == Inside) return;
    dodge_ = 0.55f;
    dodgeDir_ = direction;
    if (activity_ == Sit || activity_ == Partner) {
        seat_ = -1;
        StartActivity(Idle, 1.5f);
    }
    if (travelling_) {   // the old path may be blocked now
        travelling_ = false;
        StartActivity(Idle, 1.0f);
    }
}

void Pedestrian::Update(float dt)
{
    bubbleTime_ = std::max(0.0f, bubbleTime_ - dt);
    if (speakFor_ > 0.0f) {
        speakFor_ -= dt;
        SetSpeaking(speakFor_ > 0.0f);
    }
    NPC::Update(dt);
}

void Pedestrian::CollectColliders(std::vector<BoundingBox>& out) const
{
    if (!visible_ || following_) return;   // friends who follow you never block your way
    out.push_back({{position_.x - 0.28f, position_.y, position_.z - 0.28f}, {position_.x + 0.28f, position_.y + 1.8f, position_.z + 0.28f}});
}

// ===================================================================== Crowd
float Crowd::Rand(float lo, float hi) { return std::uniform_real_distribution<float>(lo, hi)(rng_); }

Pedestrian& Crowd::Create(Kind kind, std::vector<Vector3> route, float speed, float yawDeg, bool free)
{
    const int n = counter_++;
    const unsigned seed = static_cast<unsigned>(1000 + n * 37);
    Appearance look = MakeLook(kind, seed);
    const char* name;
    if (kind == Kind::Elder || kind == Kind::Teacher) name = kFacultyNames[faculty_++ % Len(kFacultyNames)];
    else if (kind == Kind::Guard || kind == Kind::Driver || kind == Kind::Janitor || kind == Kind::Groundskeeper || kind == Kind::Staff || kind == Kind::CanteenStaff)
        name = kStaffNames[staff_++ % Len(kStaffNames)];
    else if (kind == Kind::Librarian || (kind == Kind::Student && n % 3 == 1)) {
        name = kWomenNames[women_++ % Len(kWomenNames)];
        const Color scarves[6] = {{150, 60, 90, 255}, {50, 90, 110, 255}, {210, 190, 160, 255}, {40, 44, 60, 255}, {120, 150, 110, 255}, {176, 120, 150, 255}};
        look.hair = HairStyle::Scarf;
        look.capColor = scarves[(n / 3) % 6];
        look.beard = look.moustache = look.stubble = false;
        look.top = Top::Polo;
        look.sleeves = Sleeves::Long;
        look.height *= 0.95f;
        look.shoulderWidth = 0.9f;
        look.belt = false;
    } else
        name = kMenNames[men_++ % Len(kMenNames)];
    const Trait trait = static_cast<Trait>((n * 5 + n / 6) % 6);
    const float pace = trait == Trait::Sporty ? 1.25f : trait == Trait::Shy ? 0.9f : 1.0f;
    auto p = std::make_unique<Pedestrian>(name, PersonaFor(kind), look, std::move(route), speed * pace, yawDeg, trait, free, textures_, seed);
    walkers_.push_back(p.get());
    people_.push_back(std::move(p));
    return *walkers_.back();
}

void Crowd::Add(Kind kind, std::vector<Vector3> route, float speed, float yawDeg) { Create(kind, std::move(route), speed, yawDeg, false); }

// People without a fixed route start somewhere sensible and then live their own day.
void Crowd::AddFree(Kind kind, int count)
{
    const BoundingBox b = place_->Bounds();
    const Vector3 home = place_->SpawnEye();
    for (int i = 0; i < count; ++i) {
        Vector3 p{home.x, 0, home.z};
        for (int tries = 0; tries < 60; ++tries) {
            const Vector3 q{Rand(std::max(home.x - 30, b.min.x + 1), std::min(home.x + 30, b.max.x - 1)), 0,
                            Rand(std::max(home.z - 30, b.min.z + 1), std::min(home.z + 30, b.max.z - 1))};
            if (!nav_.Free(q) || Vector3Distance(q, {home.x, 0, home.z}) < 3.0f || nav_.Path(q, p).empty()) continue;
            p = q;
            break;
        }
        p.y = place_->GroundY(p.x, p.z);
        Create(kind, {p}, Rand(0.95f, 1.25f), Rand(0, 360), true);
    }
}

void Crowd::Enter(int area, const Area* place)
{
    people_.clear();
    walkers_.clear();
    chatA_ = chatB_ = nullptr;
    place_ = place;
    playerSeat_ = -1;
    if (!place_) return;
    // Every area starts further down the lists, so nobody shares a name.
    counter_ = area * 13;
    const int men[6] = {0, 8, 17, 21, 27, 34}, women[6] = {0, 1, 3, 5, 8, 11}, staff[6] = {0, 1, 2, 3, 4, 7}, faculty[6] = {0, 0, 0, 1, 2, 3};
    men_ = men[area];
    women_ = women[area];
    staff_ = staff[area];
    faculty_ = faculty[area];
    rng_.seed(static_cast<unsigned>(99 + area));
    seats_ = place_->SitSpots();
    spots_ = place_->NpcSpots();
    SetObstacles(place_->FixedColliders());
    using V = Vector3;
    switch (area) {
    case 0:   // cricket ground
        Add(Kind::Cricketer, {V{-8, 0, 30}, V{-2, 0, 26}, V{6, 0, 30}}, 1.1f);
        Add(Kind::Cricketer, {V{-26, 0, -12}, V{-18, 0, -22}, V{-30, 0, -24}}, 2.0f);
        Add(Kind::Cricketer, {V{20, 0, 12}, V{26, 0, 20}, V{14, 0, 22}}, 1.6f);
        Add(Kind::Cricketer, {V{2.0f, 0, -13.5f}}, 1.0f, 180);
        Add(Kind::Groundskeeper, {V{6.0f, 0, -7}, V{6.0f, 0, -1}}, 0.7f);
        Add(Kind::Cricketer, {V{-38, 0, 28}}, 1.0f, 120);
        AddFree(Kind::Student, 4);
        break;
    case 1:   // sports complex
        Add(Kind::Basketballer, {V{-14, 0.1f, 0}, V{-8, 0.1f, 4}, V{-12, 0.1f, 8}}, 1.8f);
        Add(Kind::Basketballer, {V{-2, 0.1f, -2}, V{2, 0.1f, 6}, V{-6, 0.1f, 2}}, 1.6f);
        Add(Kind::Basketballer, {V{6, 0.1f, -3}, V{8, 0.1f, 5}}, 1.4f);
        Add(Kind::Footballer, {V{30, 0.03f, 6}, V{40, 0.03f, 10}, V{34, 0.03f, 15}}, 2.0f);
        Add(Kind::Footballer, {V{42, 0.03f, 16}, V{28, 0.03f, 12}, V{38, 0.03f, 5}}, 1.9f);
        Add(Kind::Staff, {V{12, 0.1f, -15.5f}}, 1.0f, 0);
        AddFree(Kind::Student, 6);
        break;
    case 2:   // basement
        Add(Kind::Janitor, {V{-27.5f, 0, -28}, V{-27.5f, 0, 4}}, 0.6f);
        Add(Kind::Elder, {V{-28.2f, 0, -8}}, 1.0f, 90);
        AddFree(Kind::Student, 6);
        break;
    case 3:   // Academic Block III
        Add(Kind::Guard, {V{-36, 0, 30}}, 1.0f, 180);
        Add(Kind::Elder, {V{-8, 0.03f, -3}, V{-12, 0.03f, 6}}, 0.7f);
        AddFree(Kind::Student, 9);
        break;
    case 4:   // bus stand
        Add(Kind::Driver, {V{8.0f, 0, -8}}, 1.0f, 90);
        Add(Kind::Driver, {V{8.0f, 0, -0.5f}}, 1.0f, 60);
        Add(Kind::Guard, {V{66.5f, 0, 35.5f}}, 1.0f, 180);
        Add(Kind::Elder, {V{12, 0, 12}, V{18, 0, 14}}, 0.7f);
        AddFree(Kind::Student, 9);
        break;
    case 5:   // inside Block III
        Add(Kind::CanteenStaff, {V{-24.7f, 0, 6.4f}}, 1.0f, -90);
        Add(Kind::Librarian, {V{6.8f, 0, -4.2f}}, 1.0f, 180);
        Create(Kind::Teacher, {V{-23.4f, 0, -7.2f}}, 1.0f, -90, false).StartTeaching();
        Add(Kind::Janitor, {V{-22, 0, 1.2f}, V{22, 0, 1.2f}}, 0.6f);
        AddFree(Kind::Student, 10);
        break;
    default: break;
    }
}

void Crowd::SetObstacles(const std::vector<BoundingBox>& solid)
{
    if (!place_) return;
    nav_.Build(place_->Bounds(), solid, place_->Outdoor() ? 0.75f : 0.4f, 0.32f);
    // Anyone standing where something now is steps aside.
    for (Pedestrian* p : walkers_) {
        const Vector3 at = p->GetPosition();
        if (!p->Free() || p->Doing() == Pedestrian::Sit || nav_.Free(at)) continue;
        bool moved = false;
        for (float r = 0.5f; r < 12.0f && !moved; r += 0.5f)
            for (int k = 0; k < 16 && !moved; ++k) {
                const Vector3 by{std::cos(k * PI / 8) * r, 0, std::sin(k * PI / 8) * r};
                if (!nav_.Free(Vector3Add(at, by))) continue;
                p->Nudge(by);
                moved = true;
            }
    }
}

void Crowd::ClearField(const BoundingBox& f, bool playing)
{
    for (Pedestrian* p : walkers_) {
        if (!playing) {
            if (p->Doing() != Pedestrian::Inside) p->SetHidden(false);
            continue;
        }
        const Vector3 at = p->GetPosition();
        const bool onField = at.x > f.min.x - 6 && at.x < f.max.x + 6 && at.z > f.min.z - 6 && at.z < f.max.z + 6;
        if (p->Following() || (!p->Free() && onField)) p->SetHidden(true);
    }
}

bool Crowd::SeatTaken(int seat) const
{
    return std::any_of(walkers_.begin(), walkers_.end(), [seat](const Pedestrian* p) { return p->SeatTaken() == seat; });
}

// Somebody has nothing to do: pick the next thing, by personality and time of day.
void Crowd::GivePlan(Pedestrian& p)
{
    Pedestrian::Plan plan;
    const Vector3 at = p.GetPosition();
    const bool late = place_->Outdoor() && night_ > 0.6f;

    std::vector<const NpcSpot*> doors, waits, stands;
    for (const NpcSpot& s : spots_) (s.kind == NpcSpot::Door ? doors : s.kind == NpcSpot::Wait ? waits : stands).push_back(&s);
    auto go = [&](Vector3 to) {
        plan.path = nav_.Path(at, to);
        for (Vector3& v : plan.path) v.y = place_->GroundY(v.x, v.z);
        return !plan.path.empty();
    };

    if (p.Doing() == Pedestrian::Inside && late && Rand(0, 1) < 0.75f) {   // gone home for the night
        plan.then = Pedestrian::Inside;
        plan.seconds = Rand(15, 40);
        plan.path = {at};
        p.Begin(plan);
        return;
    }
    const Trait t = p.Personality();
    for (int tries = 0; tries < 6; ++tries) {
        const float roll = Rand(0, 1);
        const float sitChance = t == Trait::Studious || t == Trait::Shy ? 0.5f : t == Trait::Sporty ? 0.15f : 0.32f;
        if (late && !doors.empty() && roll < 0.7f) {
            const NpcSpot& d = *doors[rng_() % doors.size()];
            if (!go(d.pos)) continue;
            plan.then = Pedestrian::Inside;
            plan.seconds = Rand(15, 40);
        } else if (roll < sitChance && !seats_.empty()) {
            const int s = static_cast<int>(rng_() % seats_.size());
            const SitSpot& seat = seats_[static_cast<size_t>(s)];
            if (SeatTaken(s) || s == playerSeat_ || Vector3Distance(seat.pos, at) > 45) continue;
            const float a = seat.yawDeg * DEG2RAD;
            if (!go({seat.pos.x - std::sin(a) * 0.5f, 0, seat.pos.z - std::cos(a) * 0.5f})) continue;
            plan.then = Pedestrian::Sit;
            plan.seconds = Rand(14, 40);
            plan.yawDeg = seat.yawDeg;
            plan.seat = s;
            plan.place = seat.pos;
        } else if (roll < sitChance + 0.15f && !waits.empty()) {
            const NpcSpot& w = *waits[rng_() % waits.size()];
            const bool used = std::any_of(walkers_.begin(), walkers_.end(), [&](const Pedestrian* o) {
                return o != &p && Vector3Distance(o->GetPosition(), w.pos) < 0.8f;
            });
            if (used || !go(w.pos)) continue;
            plan.then = Pedestrian::Wait;
            plan.seconds = Rand(10, 25);
            plan.yawDeg = w.yawDeg;
        } else if (roll < sitChance + 0.27f && !doors.empty()) {
            const NpcSpot& d = *doors[rng_() % doors.size()];
            if (!go(d.pos)) continue;
            plan.then = Pedestrian::Inside;
            plan.seconds = Rand(5, 16);
        } else {   // a stroll
            const BoundingBox b = place_->Bounds();
            Vector3 to{};
            if (!stands.empty() && Rand(0, 1) < 0.5f) {
                const NpcSpot& s = *stands[rng_() % stands.size()];
                to = s.pos;
                plan.yawDeg = s.yawDeg;
            } else {
                to = {Rand(std::max(at.x - 22, b.min.x + 1), std::min(at.x + 22, b.max.x - 1)), 0,
                      Rand(std::max(at.z - 22, b.min.z + 1), std::min(at.z + 22, b.max.z - 1))};
                if (!nav_.Free(to)) continue;
                plan.yawDeg = Rand(0, 360);
            }
            if (!go(to)) continue;
            plan.then = Rand(0, 1) < 0.4f ? Pedestrian::Phone : Pedestrian::Idle;
            plan.seconds = Rand(2, 7);
        }
        p.Begin(plan);
        return;
    }
    // Nowhere to go right now: stay a moment.
    plan.path = {at};
    plan.then = Pedestrian::Idle;
    plan.seconds = 2.0f;
    plan.yawDeg = Rand(0, 360);
    p.Begin(plan);
}

// Two people who stand about near each other start to chat, taking turns.
void Crowd::PairUp()
{
    for (Pedestrian* a : walkers_)
        for (Pedestrian* b : walkers_) {
            if (a >= b || !a->Free() || !b->Free() || a->Following() || b->Following() || a->Reacting() || b->Reacting()) continue;
            auto loose = [](const Pedestrian* p) { return p->Doing() == Pedestrian::Idle || p->Doing() == Pedestrian::Phone; };
            const Vector3 pa = a->GetPosition(), pb = b->GetPosition();
            const float d = Vector3Distance(pa, pb);
            if (!loose(a) || !loose(b) || d > 9.0f || d < 0.5f || !nav_.Straight(pa, pb)) continue;
            chatLeft_ = 13.0f;
            const Vector3 dir = Vector3Scale(Vector3Subtract(pa, pb), 1.0f / d);
            const Vector3 meet = Vector3Add(pa, Vector3Scale(dir, -1.15f));
            a->SetPartner(meet, chatLeft_ + d);
            Pedestrian::Plan walk;
            walk.path = {meet};
            walk.then = Pedestrian::Partner;
            walk.seconds = chatLeft_;
            b->Begin(walk);
            b->SetPartnerPoint(pa);
            chatA_ = a;
            chatB_ = b;
            chatTimer_ = d / 1.1f;
            chatLeft_ += chatTimer_;
            chatLine_ = 0;
            chatTopic_ = static_cast<int>(rng_() % ChatTopics().size());
            return;
        }
}

// Friends who walk with you: look for a fresh way to you now and then.
void Crowd::UpdateFollowers(float dt)
{
    followTimer_ -= dt;
    if (followTimer_ > 0.0f) return;
    followTimer_ = 0.4f;
    int place = 0;
    for (Pedestrian* p : walkers_) {
        if (!p->Following()) continue;
        const Vector3 at = p->GetPosition();
        Vector3 to{playerEye_.x, 0, playerEye_.z};
        const float d = std::hypot(to.x - at.x, to.z - at.z), stop = 1.7f + 0.7f * place++;
        if (playerBusy_ || d < stop) {
            p->SetFollowPath({}, false);
            continue;
        }
        std::vector<Vector3> path = nav_.Path(at, to);
        if (!path.empty()) {   // stop just short of you
            const Vector3 before = path.size() > 1 ? path[path.size() - 2] : at;
            const Vector3 back = Vector3Subtract(before, path.back());
            const float len = std::hypot(back.x, back.z);
            if (len > stop) path.back() = Vector3Add(path.back(), Vector3Scale({back.x, 0, back.z}, (stop - 0.2f) / len));
            for (Vector3& v : path) v.y = place_->GroundY(v.x, v.z);
        }
        p->SetFollowPath(path, d > 7.0f);
    }
}

void Crowd::Update(float dt, Vector3 playerEye)
{
    if (!place_) return;
    playerEye_ = playerEye;
    UpdateFollowers(dt);
    for (Pedestrian* p : walkers_) {
        p->SetPlayerEye(playerEye);
        if (p->ReadyForPlan()) GivePlan(*p);
        p->Update(dt);
        const Vector3 at = p->GetPosition();
        p->SetGround(place_->GroundY(at.x, at.z));
    }
    // Nobody walks through anybody.
    for (Pedestrian* a : walkers_)
        for (Pedestrian* b : walkers_) {
            if (a >= b || !a->IsVisible() || !b->IsVisible()) continue;
            const Vector3 d = Vector3Subtract(a->GetPosition(), b->GetPosition());
            const float len = std::hypot(d.x, d.z);
            if (len > 0.5f || len < 0.001f) continue;
            const Vector3 push = Vector3Scale({d.x, 0, d.z}, (0.5f - len) / len * 0.5f);
            auto move = [&](Pedestrian* p, Vector3 by) {
                if (p->Doing() != Pedestrian::Sit && nav_.Free(Vector3Add(p->GetPosition(), by))) p->Nudge(by);
            };
            move(a, push);
            move(b, Vector3Negate(push));
        }

    // Conversations between friends.
    if (chatA_) {
        chatLeft_ -= dt;
        chatTimer_ -= dt;
        const bool broken = chatA_->Reacting() || chatB_->Reacting() || chatA_->Following() || chatB_->Following();
        if (broken || chatLeft_ <= 0.0f) {
            chatA_ = chatB_ = nullptr;
            pairTimer_ = 3.0f;
        } else if (chatTimer_ <= 0.0f) {
            const auto& topic = ChatTopics()[static_cast<size_t>(chatTopic_)];
            if (chatLine_ < static_cast<int>(topic.size())) (chatLine_ % 2 ? chatB_ : chatA_)->Say(topic[static_cast<size_t>(chatLine_)], 2.9f);
            ++chatLine_;
            chatTimer_ = 3.1f;
        }
    } else if ((pairTimer_ -= dt) <= 0.0f) {
        pairTimer_ = 1.5f;
        PairUp();
    }

    // The lecture goes on, and people say something as you pass.
    passTimer_ -= dt;
    if (passTimer_ <= 0.0f) {
        passTimer_ = Rand(3.0f, 6.0f);
        for (Pedestrian* p : walkers_) {
            const float d = Vector3Distance(p->GetPosition(), {playerEye_.x, p->GetPosition().y, playerEye_.z});
            if (p->HasBubble() || p->Reacting() || !p->CanTalk() || p == chatA_ || p == chatB_) continue;
            if (p->Doing() == Pedestrian::Teach && d < 14.0f) {
                p->Say(AnyOf(LessonLines(), rng_), 3.4f);
                break;
            }
            if (d < 4.0f && d > 1.0f && Rand(0, 1) < 0.6f) {
                p->Say(p->LineWhen("pass"), 2.2f);
                break;
            }
        }
    }
}

void Crowd::Draw(Renderer& r) const
{
    for (const auto& p : people_) p->Draw(r);
}

void Crowd::DrawTransparent(Renderer& r) const
{
    for (const auto& p : people_) p->DrawTransparent(r);
}

void Crowd::CollectColliders(std::vector<BoundingBox>& out) const
{
    for (const auto& p : people_) p->CollectColliders(out);
}

NPC* Crowd::InFront(Vector3 feet, Vector3 forward, float maxDistance)
{
    NPC* best = nullptr;
    float bestD = maxDistance;
    for (auto& p : people_) {
        Vector3 to = Vector3Subtract(p->GetPosition(), feet);
        if (std::fabs(to.y) > 1.5f) continue;
        to.y = 0;
        const float d = Vector3Length(to);
        if (d > bestD || d < 0.01f || Vector3DotProduct(to, forward) / d < 0.35f || !p->CanTalk()) continue;
        bestD = d;
        best = p.get();
    }
    return best;
}
