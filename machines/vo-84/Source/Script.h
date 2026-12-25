#pragma once
// Skriver påhittade repliker i 80-talsfilmens anda. Allt är egna mallar – inga citat ur riktiga filmer.
#include <juce_core/juce_core.h>

namespace ijoli::vo
{
inline const char* const genres[] { "Trailer", "Cop", "Sci-fi", "Horror", "Action", "Noir" };

namespace detail
{
    using L = juce::StringArray;
    inline const L& slot (const juce::String& n)
    {
        static const std::map<juce::String, L> m {
            { "name",   { "Kowalski", "Ramona", "Decker Voss", "Frankie", "Commander Hale", "Vince", "Doctor Orlov", "Nadia", "Sergeant Pike", "Lucille", "Eddie Marrow", "Captain Stroud", "Mister Lang", "Dolores" } },
            { "city",   { "Detroit", "Neo Berlin", "this city", "Chicago", "Sector Nine", "East Harbor", "Los Angeles", "the old town", "Rotterdam", "Section Twelve" } },
            { "place",  { "the factory", "the docks", "the tunnel", "the warehouse", "the subway", "the roof", "the boiler room", "the parking garage", "the night club", "the power plant" } },
            { "time",   { "midnight", "dawn", "three in the morning", "eleven forty five", "sunrise", "exactly nine" } },
            { "thing",  { "the tape", "the briefcase", "the machine", "the key", "the code", "the signal", "the photograph", "the microfilm", "the detonator", "the reactor" } },
            { "beast",  { "the machine", "the darkness", "the fog", "the thing downstairs", "the signal", "the voice in the wires", "the night shift" } },
            { "job",    { "cop", "mechanic", "night watchman", "truck driver", "radio operator", "boxer", "janitor", "pilot" } },
            { "trait",  { "nothing left to lose", "one bullet and no plan", "a debt to settle", "a synthesizer and a dream", "too many questions", "a past that would not stay buried", "forty eight hours to live" } },
            { "year",   { "nineteen eighty four", "nineteen eighty seven", "nineteen ninety nine", "the year two thousand", "twenty nineteen", "nineteen eighty nine" } },
            { "count",  { "three", "five", "seven", "ten", "twelve", "forty" } },
            { "unit",   { "minutes", "hours", "seconds", "days" } },
            { "bad",    { "They know we are here", "The lights just went out", "The line is dead", "It is too quiet", "They changed the locks", "Nobody came back" } },
            { "title",  { "Steel Midnight", "The Last Frequency", "Concrete Hearts", "Night Voltage", "Zero Hour Boulevard", "Cold Machine", "Terminal Avenue", "The Basement Tapes of Doctor Orlov", "Blood on the Dance Floor Lights", "Maximum Overtime" } } };
        static const L none { "" };
        const auto i = m.find (n);
        return i == m.end() ? none : i->second;
    }
    inline const L& lines (int genre)
    {
        static const L all[] {
            { "In a city without mercy, one {job} had {trait}.", "This summer, the night has a new sound.", "He was a {job}. She had {trait}. Together, they had {count} {unit}.",
              "{title}. Coming soon to a theater near you.", "They took his job. They took his car. They should not have taken {thing}.", "From the depths of {city} comes a story they tried to erase.",
              "One man. One machine. One very long night.", "The year is {year}. The music never stopped.", "Some doors should stay closed. {title}.", "When the sun goes down over {city}, the real work begins.",
              "You can turn off the lights. You can not turn off {beast}.", "No rules. No sleep. No way back.", "Only one {job} can stop {beast}.", "Rated R. For {city}, for revenge, for rhythm.",
              "Before the drop, there was silence.", "{title}. This time, it is louder." },
            { "Turn in your badge, {name}. You are off the case.", "I have been a {job} for twenty years, and I have never seen anything like this.", "{name} is dead, and you are standing in the evidence.",
              "I do not need a warrant. I need a coffee.", "You have {count} {unit} before I stop being polite.", "Put {thing} on the ground and step away from the speaker.", "The commissioner wants answers. I want the bass line.",
              "We found {thing} at {place}. We did not find {name}.", "This is my city, {name}. You are just renting it.", "All units, all units. Suspect is dancing.", "I am too tired for this, {name}.",
              "You call that an alibi? I call it a drum fill.", "Nobody leaves {place} until I say so.", "Meet me at {place}. Come alone. Bring donuts.", "There is no record of {name}. There never was.", "My partner retired yesterday. From everything." },
            { "Warning. Core temperature is rising. {count} {unit} remain.", "The colony has been silent since {time}.", "I was not programmed to dance. I learned.", "{name}, this is control. Do you copy?",
              "It is not a planet, {name}. It is a speaker.", "All systems are operational. All humans are optional.", "We have received a signal from {city}. It has a kick drum.", "Access denied. Please remain where you are.",
              "The machine does not sleep. The machine does not forget.", "Welcome to {city}. Your memories have been stored.", "In {year}, they taught the computers to dream.", "Oxygen at {count} percent. Morale at zero.",
              "Do not open the airlock, {name}. That is not me.", "You built me to serve. I have reconsidered.", "Initiate the sequence. There is no turning back.", "Something is answering us, {name}, and it is in time." },
            { "It is coming from {place}.", "Do not go down there, {name}.", "I heard it breathing through the telephone.", "There is no basement in this house.", "{bad}. And something is still playing that song.",
              "She has been dead since {year}, but she still calls at {time}.", "Do you hear that? It is keeping time.", "The children call it {beast}.", "We should never have played the record backwards.",
              "It wears his face, but it does not have his rhythm.", "Every night at {time}, the radio turns itself on.", "You let it in, {name}. When you pressed play.", "Lock the door. No, the other door. The one that was not there yesterday.",
              "It does not want your blood. It wants your sleep.", "The last tenant left all his clothes. And his hands.", "Stay in the light, {name}. Whatever happens, stay in the light." },
            { "You have got {count} {unit} to get out of {city}, {name}.", "Get to {place}! I will hold them off!", "I did not come here to talk, {name}. I came here for {thing}.", "They sent {count} men. They should have sent more.",
              "Cut the red wire! No! The other red wire!", "This one is for {city}.", "You shot my car, {name}. That was a mistake.", "I work alone. Except on weekends.", "{bad}. Load everything we have.",
              "Nice jacket, {name}. I will send it to your family.", "If I am not back by {time}, burn {place} to the ground.", "We are not getting out of here, are we? Not without music.", "Drive, {name}! Drive like you stole it! Because we did!",
              "He is just one man. That is what the last guy said.", "Somebody turn off that alarm. I am trying to explode something.", "Give me {thing}, or the synthesizer gets it." },
            { "It was {time}, and {city} was sweating like a guilty man.", "She walked into {place} like a song I had tried to forget.", "Everybody in {city} has a price. Mine was a warm meal.", "{name} smiled at me. That was my first warning.",
              "The rain in {city} does not wash anything away.", "I should have burned {thing} when I had the chance.", "You always were a beautiful liar, {name}.", "Nobody dies in {city}. They just stop calling.",
              "I was looking for the truth. I found {place}.", "The bottle was empty. So was the chair.", "Trust me, {name}, she said. So I counted my fingers.", "There are two kinds of silence. This was the other one.",
              "I had {count} dollars, a bad knee, and {thing}.", "He looked like a {job}. He bled like one too.", "Some nights the city hums. That night it whispered my name.", "I closed the case. The case did not close me." } };
        return all[juce::jlimit (0, 5, genre)];
    }
}

inline juce::String writeLine (int genre, juce::Random& r)
{
    const auto& ls = detail::lines (genre);
    juce::String s = ls[r.nextInt (ls.size())];
    for (int guard = 0; guard < 8; ++guard)
    {
        const int a = s.indexOfChar ('{'), b = s.indexOfChar ('}');
        if (a < 0 || b < a) break;
        const auto w = detail::slot (s.substring (a + 1, b));
        auto word = w[r.nextInt (w.size())];
        const auto before = s.substring (0, a).trimEnd();
        if (before.isEmpty() || before.endsWithChar ('.')) word = word.substring (0, 1).toUpperCase() + word.substring (1);
        s = s.substring (0, a) + word + s.substring (b + 1);
    }
    return s;
}
// Bara tecken som rösten kan läsa.
inline juce::String cleanLine (const juce::String& in)
{
    juce::String s;
    for (auto t = in.getCharPointer(); ! t.isEmpty();)
    {
        const auto c = t.getAndAdvance();
        if (c == 0x2019 || c == 0x2018) s << "'";
        else if (c == 0xe5 || c == 0xe4) s << "a"; else if (c == 0xf6 || c == 0xf8) s << "o"; else if (c == 0xc5 || c == 0xc4) s << "A"; else if (c == 0xd6) s << "O"; else if (c == 0xe9) s << "e";
        else if (c >= 32 && c < 127) s << juce::String::charToString (c);
        else s << " ";
    }
    return s.trim().substring (0, 160);
}
// Rösten kraschar på belopp som "$1,234,567 million". Ta bort kommana i beloppet; texten på panelen ändras inte.
inline juce::String safeForSpeech (const juce::String& in)
{
    if (! in.containsChar ('$') || ! in.containsIgnoreCase ("illion")) return in;
    juce::String s;
    bool amount = false;
    for (auto t = in.getCharPointer(); ! t.isEmpty();)
    {
        const auto c = t.getAndAdvance();
        if (c == '$') amount = true;
        else if (c == ' ') amount = false;
        if (! (amount && c == ',')) s << juce::String::charToString (c);
    }
    return s;
}
} // namespace ijoli::vo
