        // ================================================================ v1.1: 56 nya kit (läggs sist, inkluderas i Kits.cpp)
        // Nytt här: mönster A–D med kedja (.alt/.chain), villkor per steg (/1:2, /fill …) och parameterlås (.lk).
        using namespace seq;
        const char* const four = "X . . . X . . . X . . . X . . .";
        const char* const back = ". . . . X . . . . . . . X . . .";
        const char* const offs = ". . x . . . x . . . x . . . x .";
        auto add = [&list] (const K& k) { list.push_back (k); };
        // Kick: stämning, längd, klick, drive. Hattar: längd och ton (stängd, öppen).
        auto kik = [] (K& k, float tune, float decay, float snap, float drive, float cutoff = 6000)
        {
            k.v (kick, pid::sTune, tune).v (kick, pid::sDecay, decay).v (kick, pid::sTone, 0.4f)
             .v (kick, pid::sSnap, snap).v (kick, pid::sDrive, drive).v (kick, pid::sCutoff, cutoff);
        };
        auto hats = [] (K& k, float cd, float ct, float od = 0.3f, float ot = 0.5f)
        {
            k.v (closedHat, pid::sDecay, cd).v (closedHat, pid::sTone, ct).v (openHat, pid::sDecay, od).v (openHat, pid::sTone, ot);
        };

        // ---------------------------------------------------------------- Straight
        { K k ("Iron Gate", "Straight"); kik (k, -3, .42f, .4f, .35f); hats (k, .14f, .6f);
          k.p (kick, four).p (clap, back).p (closedHat, "x - o - x - o - x - o - x - o x/4:4").p (openHat, offs)
           .alt (1, clap, ". . . . X . . . . . . . X . . X").alt (1, closedHat, "x - o - x - o - x - o - x*2 - x*2 -")
           .chain ("AAAB").g (pid::humanize, .1f); add (k); }
        { K k ("Platform Nine", "Straight"); kik (k, -2, .38f, .5f, .2f); hats (k, .1f, .75f, .22f, .7f);
          k.v (rim, pid::sLevel, .4f).p (kick, four).p (rim, ". . . o . . o . . . . o . . o/2:2 .").p (closedHat, "X o x o X o x o X o x o X o x o").p (openHat, offs)
           .lk (rim, 7, lkTune, 5).lk (rim, 12, lkTune, -4).g (pid::humanize, .08f); add (k); }
        { K k ("Grey Tower", "Straight"); kik (k, -4, .5f, .25f, .3f); hats (k, .18f, .35f, .35f, .35f);
          k.v (snare, pid::sTune, -4).v (snare, pid::sLevel, .5f).p (kick, four).p (snare, ". . . . x . . . . . . . x . . -/4:4").p (closedHat, ". - x - . - x - . - x - . - x -").p (openHat, ". . . . . . . . . . . . . . x/2:2 .")
           .rumble (.3f, .45f, 140, .35f, .7f); add (k); }
        { K k ("Signal Box", "Straight"); kik (k, -1, .35f, .6f, .15f, 9000); hats (k, .12f, .8f, .2f, .8f);
          k.v (cymbal, pid::sDecay, .25f).v (cymbal, pid::sLevel, .28f).p (kick, four).p (clap, ". . . . X . . . . . . . X . . .").p (cymbal, "x . . x . . x . . x . . x . . .").p (closedHat, "o o x o o o x o o o x o o o x o")
           .lk (cymbal, 4, lkTune, 3).lk (cymbal, 10, lkTune, 7).g (pid::humanize, .06f); add (k); }
        { K k ("Pressure Line", "Straight"); kik (k, -3, .45f, .35f, .5f, 4500); hats (k, .16f, .5f);
          k.p (kick, "X . . . X . . . X . . . X . . x/4:4").p (clap, ". . . . x . . . . . . . x . . .").p (openHat, "- . X . - . X . - . X . - . X .").p (tomLow, ". . . . . . . . . . . o/2:2 . . . .")
           .v (tomLow, pid::sTune, -5).rumble (.35f, .4f, 150, .5f, .7f); add (k); }
        { K k ("Clockwork Yard", "Straight"); kik (k, -2, .4f, .45f, .25f); hats (k, .09f, .7f);
          k.v (rim, pid::sTone, .7f).p (kick, four).p (rim, "x . o x . o x . o x . o x . o .").p (closedHat, "x x x x x x x x x x x x x x x x").p (clap, ". . . . . . . . . . . . X . . .")
           .lk (closedHat, 3, lkDecay, .3f).lk (closedHat, 7, lkDecay, .35f).lk (closedHat, 11, lkDecay, .3f).lk (closedHat, 15, lkDecay, .45f); add (k); }
        { K k ("Night Freight", "Straight"); kik (k, -5, .5f, .3f, .4f, 5000); hats (k, .2f, .4f, .4f, .4f);
          k.p (kick, four).p (openHat, offs).p (snare, ". . . . . . . . . . . . x . -/2:2 -/2:2").p (closedHat, "- . . - - . . - - . . - - . . -").v (snare, pid::sLevel, .5f)
           .alt (1, kick, "X . . . X . . . X . . . X . x .").chain ("AAAAAAAB").rumble (.4f, .5f, 130, .45f, .75f); add (k); }
        { K k ("White Tiles", "Straight"); kik (k, 0, .3f, .55f, .1f, 12000); hats (k, .11f, .85f, .18f, .85f);
          k.p (kick, four).p (clap, back).p (closedHat, ". x . x . x . x . x . x . x . x").p (openHat, ". . o . . . o . . . o . . . X .").p (rim, ". . . . . . . . . x/3:4 . x/3:4 . . . .")
           .v (clap, pid::sTone, .7f).g (pid::swing, .08f); add (k); }

        // ---------------------------------------------------------------- Groove
        { K k ("Side Street", "Groove"); kik (k, -2, .42f, .35f, .2f); hats (k, .17f, .55f);
          k.p (kick, "X . . . X . . o/2:2 X . . . X . . .").p (clap, back).p (closedHat, "x>6 - o>14 - x>6 - o>14 x x>6 - o>14 - x>6 x o>14 -").p (openHat, ". . x>10 . . . x>10 . . . x>10 . . . x>10 .").p (rim, ". . . x . . . . . . x . . . . .")
           .g (pid::swing, .22f).g (pid::humanize, .15f); add (k); }
        { K k ("Loose Cable", "Groove"); kik (k, -3, .4f, .4f, .25f); hats (k, .14f, .6f);
          k.p (kick, four).p (snare, ". -?50 . . x . . -?60 . -?40 . . x . -/2:2 -").p (closedHat, "x . x o . x x . x . x o . x x .").p (tomMid, ". . . . . . . . . . . . . o/2:4 . o/4:4")
           .v (snare, pid::sSnap, .6f).v (snare, pid::sLevel, .55f).g (pid::swing, .18f).g (pid::humanize, .2f).seed (5); add (k); }
        { K k ("Five Against Four", "Groove"); kik (k, -3, .45f, .3f, .3f); hats (k, .13f, .65f);
          k.p (kick, four).p (rim, "x . . o .").p (closedHat, "x - o x - o -").p (openHat, ". . x . . . x .").p (tomLow, ". . . . o . . . . . -").len (rim, 5).len (closedHat, 7).len (openHat, 8).len (tomLow, 11)
           .lk (rim, 1, lkTune, -3).lk (rim, 4, lkTune, 4).g (pid::humanize, .12f).rumble (.25f, .4f, 140, .3f, .7f); add (k); }
        { K k ("Rubber Floor", "Groove"); kik (k, -4, .48f, .2f, .3f); hats (k, .2f, .45f);
          k.p (kick, "X . . . X . . . X . . x X . . .").p (clap, ". . . . X . . . . . . . X . . .").p (closedHat, "o<4 . x>12 . o<4 . x>12 -?60 o<4 . x>12 . o<4 -?40 x>12 .").p (tomLow, ". . . o . . . . . . o . . . -/2:2 .").p (tomMid, ". . . . . . -/1:2 . . . . . . o . .")
           .v (tomLow, pid::sTune, -6).v (tomMid, pid::sTune, -3).g (pid::swing, .25f).g (pid::humanize, .18f); add (k); }
        { K k ("Paper Snare", "Groove"); kik (k, -1, .36f, .5f, .15f, 9000); hats (k, .12f, .7f);
          k.v (snare, pid::sTune, 3).v (snare, pid::sDecay, .2f).v (snare, pid::sSnap, .75f).v (snare, pid::sLevel, .5f)
           .p (kick, "X . . . X . . . X . . . X . . .").p (snare, ". . - . x . - - . - . . x . - x/4:4").p (closedHat, "x . o . x . o x x . o . x x o .").p (openHat, ". . . . . . . . . . . . . . x .")
           .lk (snare, 7, lkDecay, .08f).lk (snare, 8, lkDecay, .08f).lk (snare, 16, lkDecay, .4f).g (pid::swing, .3f); add (k); }
        { K k ("Low Ceiling", "Groove"); kik (k, -4, .4f, .3f, .4f, 4000); hats (k, .1f, .4f);
          k.p (kick, "X . . . X . . . X . . . X . x/2:2 .").p (clap, back).p (closedHat, "- x - x - x - x - x - x - x - x*2").p (rim, ". . . . . . x . . x . . . . . .").p (cymbal, ". . x . . . . . . . x . . . . .")
           .v (cymbal, pid::sDecay, .2f).v (cymbal, pid::sLevel, .3f).g (pid::swing, .2f).g (pid::humanize, .1f); add (k); }
        { K k ("Turnstile", "Groove"); kik (k, -2, .42f, .45f, .2f); hats (k, .15f, .6f, .25f, .6f);
          k.p (kick, four).p (clap, ". . . . X . . . . . . . X . . .").p (rim, "x . . x . . x . . . x . . x . .").p (closedHat, "o . x . o . x . o . x . o . x .").p (openHat, ". . . . . . . x/2:2 . . . . . . . x/1:2")
           .alt (1, rim, "x . x . . x . . x . . x . x . .").alt (2, rim, ". x . . x . . x . . x . x . x x").chain ("AABAAC").g (pid::humanize, .12f); add (k); }
        { K k ("Slow Escalator", "Groove"); kik (k, -5, .52f, .2f, .25f); hats (k, .22f, .5f, .4f);
          k.p (kick, four).p (closedHat, "- - o - - o - - o - - o - - o -").p (openHat, ". . x . . . . . . . x . . . . .").p (tomHigh, "o . . . . . - . . . . . o . . . - . . .").p (clap, ". . . . . . . . . . . . x . . .").len (tomHigh, 20)
           .lk (closedHat, 3, lkCutoff, 6000).lk (closedHat, 6, lkCutoff, 9000).lk (closedHat, 9, lkCutoff, 13000).g (pid::swing, .15f).rumble (.3f, .5f, 130, .3f, .75f); add (k); }

        // ---------------------------------------------------------------- Rumble
        { K k ("Boiler Room Below", "Rumble"); kik (k, -4, .4f, .3f, .3f, 5000); hats (k, .13f, .5f);
          k.p (kick, four).p (openHat, offs).p (closedHat, "- . . - - . . - - . . - - . . -").p (clap, ". . . . . . . . . . . . o . . .").rumble (.7f, .55f, 120, .6f, .85f); add (k); }
        { K k ("Tectonic", "Rumble"); kik (k, -6, .45f, .25f, .45f, 3500); hats (k, .16f, .35f);
          k.p (kick, four).p (closedHat, ". . o . . . o . . . o . . . o -/2:2").p (tomLow, ". . . . . . . o . . . . . . o/2:2 .").v (tomLow, pid::sTune, -8).rumble (.85f, .7f, 95, .65f, .85f); add (k); }
        { K k ("Subway Draft", "Rumble"); kik (k, -3, .38f, .4f, .2f); hats (k, .1f, .7f);
          k.p (kick, four).p (closedHat, "x o - o x o - o x o - o x o - o").p (rim, ". . . . . . . x/2:2 . . . . . . x/4:4 .").rumble (.6f, .8f, 180, .3f, .9f).g (pid::humanize, .1f); add (k); }
        { K k ("Undertow", "Rumble"); kik (k, -5, .5f, .2f, .35f, 4500); hats (k, .2f, .45f, .45f);
          k.p (kick, "X . . . X . . . X . . . X . . .").p (openHat, ". . . . . . x . . . . . . . x .").p (cymbal, "o . . . . . . . . . . . . . . .").p (closedHat, "- - - - - - - - - - - - - - - -").v (cymbal, pid::sLevel, .25f)
           .rumble (.75f, .65f, 110, .5f, .95f); add (k); }
        { K k ("Dust Column", "Rumble"); kik (k, -3, .35f, .5f, .55f, 5500); hats (k, .14f, .3f);
          k.p (kick, four).p (snare, ". . . . . . . . . . . . x . . .").p (closedHat, ". - o - . - o - . - o - . - o -").p (tomMid, ". . . o . . . . . . . . . . . .").v (snare, pid::sDrive, .4f).v (snare, pid::sLevel, .45f)
           .rumble (.65f, .45f, 220, .8f, .75f); add (k); }
        { K k ("Long Corridor", "Rumble"); kik (k, -4, .42f, .3f, .2f); hats (k, .12f, .6f);
          k.p (kick, four).p (rim, "x . . . . . . . . . . . . . . . . . . . . . x . . . . . . . . .").p (closedHat, ". . x . . . x . . . x . . . x x/8:8").len (rim, 32).rumble (.7f, .95f, 130, .35f, .8f); add (k); }

        // ---------------------------------------------------------------- Broken (ny kategori: bruten kick)
        { K k ("Split Kerb", "Broken"); kik (k, -2, .42f, .45f, .3f); hats (k, .14f, .6f);
          k.p (kick, "X . . . . . X . . . X . . . . .").p (snare, ". . . . X . . . . . . . X . . .").p (closedHat, "x . x . x . x x x . x . x . x .").p (openHat, ". . . . . . . . . . . . . . x .")
           .alt (1, kick, "X . . x . . X . . . X . . x . .").chain ("AAAB").g (pid::humanize, .12f); add (k); }
        { K k ("Half Demolished", "Broken"); kik (k, -4, .5f, .35f, .5f, 4500); hats (k, .18f, .4f);
          k.p (kick, "X . . X . . . . . . X . . . . .").p (snare, ". . . . . . . . X . . . . . . -").p (closedHat, "o - x - o - x - o - x - o - x -").p (tomLow, ". . . . . . . . . . . . . o . o/2:2").v (snare, pid::sTune, -3).v (snare, pid::sDrive, .3f).v (snare, pid::sLevel, .5f)
           .rumble (.4f, .5f, 130, .5f, .6f); add (k); }
        { K k ("Kite String", "Broken"); kik (k, -1, .35f, .5f, .15f, 9000); hats (k, .1f, .75f);
          k.p (kick, "X . . . . x . . . . X . . . . x/2:2").p (clap, back).p (closedHat, "x x - x x - x x - x x - x x - x").p (rim, ". . x . . . . . x . . . . . x .").lk (rim, 9, lkTune, 5).lk (rim, 15, lkTune, -5).g (pid::swing, .12f); add (k); }
        { K k ("Stairwell", "Broken"); kik (k, -3, .45f, .4f, .3f); hats (k, .15f, .5f);
          k.p (kick, "X . . . . . . x . . X . . . . .").p (snare, ". . . . X . . -?60 . -?50 . . X . . -").p (openHat, ". . . . . . x . . . . . . . . .").p (closedHat, "x . o . x . . . x . o . x . o x*3/4:4")
           .lk (snare, 5, lkDecay, .55f).lk (snare, 13, lkDecay, .35f).g (pid::swing, .2f).g (pid::humanize, .18f); add (k); }
        { K k ("Glass Bricks", "Broken"); kik (k, 0, .32f, .6f, .2f, 10000); hats (k, .08f, .9f, .2f, .9f);
          k.p (kick, "X . . X . . X . . . . . X . . .").p (snare, ". . . . . . . . X . . . . . . .").p (closedHat, "x*2 . x . x . x*2 . x . x*3 . x . x .").p (cymbal, ". . . . x . . . . . . . . . x .").v (cymbal, pid::sDecay, .2f).v (cymbal, pid::sLevel, .3f)
           .lk (snare, 9, lkTune, 2); add (k); }
        { K k ("Tide Tables", "Broken"); kik (k, -4, .48f, .25f, .25f); hats (k, .18f, .5f, .35f);
          k.p (kick, "X . . . . . . . X . x . . . . . X . . . . . . x . . X . . . . .").len (kick, 32).p (clap, ". . . . . . . . . . . . X . . .").p (closedHat, "- o x - o x - o x - o x").len (closedHat, 12).p (openHat, ". . x . . . . . . . . . . . x/2:2 .")
           .rumble (.45f, .6f, 125, .35f, .7f).g (pid::humanize, .15f); add (k); }
        { K k ("Wrong Exit", "Broken"); kik (k, -2, .4f, .4f, .4f); hats (k, .13f, .6f);
          k.p (kick, "X . x . . . . . . x . . X . . .").p (snare, ". . . . x . . . . . . x . . . .").p (closedHat, ". x . x x . x . . x . x x . x .").p (tomHigh, ". . . . . . . o/1:3 . . . . . . . o/3:3").p (tomMid, ". . . . . . . . . . . . . . o/3:3 .")
           .v (snare, pid::sLevel, .55f).g (pid::humanize, .1f); add (k); }
        { K k ("Three Legged", "Broken"); kik (k, -3, .42f, .4f, .3f); hats (k, .12f, .65f);
          k.p (kick, "X . . X . . X . . X . . X . . .").p (clap, ". . . . . . . . . . . . X . . .").p (rim, ". x . . x . . x . . x . . x . x").p (closedHat, "o . o . o . o . o . o . o . o o")
           .alt (1, clap, ". . . . X . . . . . . . X . x .").chain ("AB", 2).v (rim, pid::sLevel, .4f); add (k); }

        // ---------------------------------------------------------------- Dub (ny kategori)
        { K k ("Harbour Dub", "Dub"); kik (k, -5, .5f, .15f, .15f, 3000); hats (k, .2f, .3f, .45f, .3f);
          k.p (kick, four).p (rim, ". . . . . . x . . . . . . . . .").p (closedHat, ". . o . . . o . . . o . . . o .").p (openHat, ". . . . . . . . . . x/2:2 . . . . .").lk (rim, 7, lkDecay, .7f).v (rim, pid::sCutoff, 4000)
           .rumble (.55f, .85f, 140, .25f, .8f).g (pid::humanize, .15f); add (k); }
        { K k ("Wet Cement", "Dub"); kik (k, -4, .55f, .1f, .2f, 2500); hats (k, .25f, .25f, .5f, .25f);
          k.v (closedHat, pid::sCutoff, 7000).v (clap, pid::sCutoff, 3500).p (kick, four).p (clap, ". . . . . . . . . . . . o . . .").p (closedHat, "- . o - - . o - - . o - - . o -").p (tomMid, ". . . . . . . . . -/2:4 . . o/2:4 . . .")
           .rumble (.6f, .75f, 120, .3f, .8f).g (pid::swing, .15f); add (k); }
        { K k ("Fog Signal", "Dub"); kik (k, -3, .45f, .2f, .15f, 4000); hats (k, .15f, .45f);
          k.p (kick, four).p (tomLow, "o . . . . . . . . . . . . . . . . . . . . . - . . . . . . . . .").len (tomLow, 32).p (openHat, ". . o . . . o . . . o . . . o .").p (snare, ". . . . . . . . . . . x/4:4 . . . .").v (tomLow, pid::sDecay, .75f).v (tomLow, pid::sTune, -7).v (snare, pid::sCutoff, 4000)
           .v (snare, pid::sLevel, .45f).rumble (.5f, .9f, 150, .2f, .75f); add (k); }
        { K k ("Echo Yard", "Dub"); kik (k, -4, .48f, .2f, .2f, 3500); hats (k, .18f, .4f);
          // Avtagande upprepningar med allt mörkare filter – eko byggt av parameterlås.
          k.p (kick, four).p (rim, "X . . x . . o . . - . . - . . .").lk (rim, 1, lkCutoff, 9000).lk (rim, 4, lkCutoff, 5000).lk (rim, 7, lkCutoff, 3000).lk (rim, 10, lkCutoff, 1800).lk (rim, 13, lkCutoff, 1100)
           .p (closedHat, ". . x . . . x . . . x . . . x -").rumble (.5f, .7f, 135, .3f, .8f); add (k); }
        { K k ("Moss", "Dub"); kik (k, -6, .5f, .1f, .1f, 2200); hats (k, .3f, .2f);
          k.v (closedHat, pid::sCutoff, 5000).p (kick, "X . . . X . . . X . . . X . . .").p (closedHat, "- - o - - - o - - - o - - - o -?50").p (rim, ". . . . . -?50 . . . . . . . -?60 . .").rumble (.65f, .8f, 105, .2f, .85f).g (pid::humanize, .25f).seed (9); add (k); }
        { K k ("Ferry Terminal", "Dub"); kik (k, -3, .44f, .25f, .2f, 5000); hats (k, .16f, .5f, .4f, .4f);
          k.p (kick, four).p (clap, ". . . . o . . . . . . . o . . .").p (openHat, ". . x . . . x . . . x . . . x .").p (cymbal, ". . . . . . . . . . . . . . . . . . . . . . . . . . . . x . . .").len (cymbal, 32).v (cymbal, pid::sLevel, .28f).v (clap, pid::sCutoff, 5000)
           .lk (openHat, 7, lkDecay, .6f).lk (openHat, 15, lkDecay, .15f).rumble (.45f, .7f, 150, .3f, .8f); add (k); }

        // ---------------------------------------------------------------- Industrial (ny kategori)
        { K k ("Rivet Gun", "Industrial"); kik (k, -2, .36f, .7f, .7f, 7000); hats (k, .1f, .8f);
          k.v (snare, pid::sDrive, .6f).v (snare, pid::sLevel, .45f).p (kick, four).p (snare, ". . . . x . . . . . . . x . . x*4/2:2").p (closedHat, "X x x x X x x x X x x x X x x x").p (rim, "x . x . . x . x x . x . . x . x").v (rim, pid::sLevel, .4f); add (k); }
        { K k ("Slag Heap", "Industrial"); kik (k, -5, .45f, .4f, .85f, 3000); hats (k, .2f, .3f);
          k.v (tomLow, pid::sDrive, .5f).v (tomLow, pid::sTune, -7).v (tomLow, pid::sLevel, .5f).p (kick, "X . . . X . . . X . . . X . x .").p (tomLow, ". . . x . . x . . . . x . . . .").p (openHat, offs).rumble (.45f, .35f, 170, .9f, .6f); add (k); }
        { K k ("Hydraulic", "Industrial"); kik (k, -3, .4f, .5f, .6f); hats (k, .15f, .6f);
          k.p (kick, four).p (snare, ". . x . . . x . . . x . . . x .").v (snare, pid::sTune, -8).v (snare, pid::sDecay, .3f).v (snare, pid::sLevel, .42f).p (clap, back).p (closedHat, "- - - - - - - - - - - - - - - -")
           .lk (snare, 3, lkTune, -8).lk (snare, 7, lkTune, -5).lk (snare, 11, lkTune, -8).lk (snare, 15, lkTune, -2).lk (snare, 15, lkDecay, .6f); add (k); }
        { K k ("Arc Welder", "Industrial"); kik (k, -1, .34f, .65f, .5f, 9000); hats (k, .12f, .9f, .25f, .9f);
          k.v (closedHat, pid::sDrive, .5f).v (closedHat, pid::sLevel, .42f).p (kick, four).p (closedHat, "x x*2 x x x x*2 x x x x*2 x x x*4 x x x").p (openHat, ". . x . . . x . . . x . . . X .").p (cymbal, "x . . . . . . . . . . . . . . .").v (cymbal, pid::sLevel, .3f)
           .lk (closedHat, 13, lkTune, 7); add (k); }
        { K k ("Pile Driver", "Industrial"); kik (k, -4, .42f, .6f, .8f, 4500); hats (k, .14f, .4f);
          k.p (kick, "X . . . X . . . X . . . X . . x").p (clap, ". . . . X . . . . . . . X . . .").v (clap, pid::sDrive, .5f).v (clap, pid::sLevel, .5f).p (tomMid, ". . o . . o . . . . o . . o . .").v (tomMid, pid::sDrive, .4f).v (tomMid, pid::sLevel, .45f)
           .alt (1, kick, "X . . . X . . . X . X . X X X X").chain ("AAAAAAAB").rumble (.3f, .3f, 200, .8f, .6f); add (k); }
        { K k ("Loading Bay", "Industrial"); kik (k, -3, .4f, .45f, .55f, 5000); hats (k, .17f, .5f);
          k.p (kick, "X . . X X . . . X . . X X . . .").p (snare, ". . . . . . . . . . . . X . . .").p (rim, ". . x . . . x . . . x . . . x*2 .").p (openHat, ". . . . . . x . . . . . . . x .").v (snare, pid::sDrive, .5f).v (snare, pid::sLevel, .48f).v (rim, pid::sDrive, .4f)
           .g (pid::humanize, .08f); add (k); }

        // ---------------------------------------------------------------- Minimal (ny kategori)
        { K k ("Two Things", "Minimal"); kik (k, -2, .4f, .35f, .1f); hats (k, .1f, .6f);
          k.p (kick, four).p (closedHat, ". . x . . . x . . . x . . . x .").lk (closedHat, 15, lkDecay, .4f); add (k); }
        { K k ("Pinhole", "Minimal"); kik (k, -3, .34f, .45f, .1f, 8000); hats (k, .05f, .85f);
          k.v (rim, pid::sDecay, .1f).v (rim, pid::sTone, .8f).p (kick, four).p (rim, ". . . x . . . . . . x . . . . .").p (closedHat, "o . o o . o . o o . o . o . o .").lk (rim, 4, lkTune, 9).lk (rim, 11, lkTune, 4).g (pid::swing, .1f); add (k); }
        { K k ("Slow Reveal", "Minimal"); kik (k, -4, .45f, .2f, .15f); hats (k, .14f, .5f);
          // Varje ljud har eget villkor – mönstret öppnar sig över åtta varv.
          k.p (kick, four).p (closedHat, ". . x . . . x . . . x . . o/2:2 x .").p (openHat, ". . . . . . . . . . . . . . x/4:4 .").p (clap, ". . . . x/3:4 . . . . . . . x/4:4 . . .").p (rim, ". . . . . . . o/2:4 . . . o/3:4 . . . .").p (tomLow, ". . . . . . . . . . . . . . . o/8:8")
           .rumble (.25f, .5f, 140, .25f, .75f); add (k); }
        { K k ("Seven Lamps", "Minimal"); kik (k, -2, .38f, .3f, .15f); hats (k, .12f, .7f);
          k.p (kick, four).p (rim, "x . . o . - .").len (rim, 7).p (closedHat, ". . x . .  . x . . . x . . . x .").p (tomHigh, "- . . . . . . . . . . o .").len (tomHigh, 13).lk (rim, 4, lkTune, 3).lk (rim, 6, lkTune, 7); add (k); }
        { K k ("Needle Drop", "Minimal"); kik (k, -3, .36f, .5f, .2f, 7000); hats (k, .08f, .5f);
          k.p (kick, four).p (snare, ". . . . . . . . . . . . -/2:2 . . .").p (closedHat, "x - - x - - x - - x - - x - - -").p (openHat, ". . . . . . . . . . x . . . . .").lk (openHat, 11, lkDecay, .15f).g (pid::humanize, .1f); add (k); }
        { K k ("Single Bulb", "Minimal"); kik (k, -5, .5f, .15f, .1f, 3500); hats (k, .16f, .35f);
          k.p (kick, four).p (clap, ". . . . . . . . . . . . . . . . . . . . . . . . . . . . x . . .").len (clap, 32).p (closedHat, ". - o - . - o - . - o - . - o -").rumble (.35f, .6f, 120, .2f, .8f); add (k); }

        // ---------------------------------------------------------------- Song: kedjor och villkor bär en hel låt
        { K k ("Song - Night Train", "Song"); kik (k, -3, .45f, .35f, .3f); hats (k, .16f, .55f); songToms (k); song (k, .6f, .5f, 1);
          k.p (kick, four).p (clap, back).p (closedHat, "x - o -?70 x - o x?50 x - o -?70 x - o x?60").p (openHat, offs).p (rim, ". . . x/2:2 . . . . . . x . . . . x/4:4")
           .alt (1, closedHat, "x o x o x o x o?60 x o x o x*2 o x x").alt (2, clap, ". . . . . . . . . . . . X . . .").alt (2, rim, "x . . x . . x . . x . . x . x .").chain ("AABAAC", 4).rumble (.35f, .45f, 145, .4f, .7f).g (pid::humanize, .15f).seed (113); add (k); }
        { K k ("Song - Red Dust", "Song"); kik (k, -4, .5f, .3f, .4f, 5000); hats (k, .18f, .4f); songToms (k); song (k, .7f, .45f, 2);
          k.p (kick, four).p (snare, ". . . . x . . -?40 . . . . x . -?50 .").v (snare, pid::sLevel, .5f).p (closedHat, "o . x -?60 o . x . o . x -?50 o x?40 x .").p (openHat, ". . x . . . x . . . x . . . x/!fill .").p (tomLow, ". . . o/2:4 . . . . . . o/4:4 . . . . .")
           .alt (1, closedHat, "x x o x x x o x x x o x x x o x?60").chain ("AAAB", 4).rumble (.55f, .6f, 125, .5f, .75f).g (pid::humanize, .18f).seed (127); add (k); }
        { K k ("Song - Cold Storage", "Song"); kik (k, -2, .4f, .5f, .25f); hats (k, .12f, .75f, .22f, .7f); songToms (k); song (k, .65f, .5f, 1);
          k.p (kick, four).p (clap, ". . . . X . . . . . . . X . . x/fill").p (closedHat, "X o x o?80 X o x o X o?70 x o X o x o?60").p (rim, "o . . o . . o . . o").len (rim, 10).v (rim, pid::sLevel, .4f).p (openHat, ". . . . . . . . . . . . . . x .")
           .alt (1, openHat, offs).chain ("AB", 8).lk (rim, 4, lkTune, 4).lk (rim, 7, lkTune, -3).rumble (.2f, .4f, 160, .3f, .65f).g (pid::humanize, .1f).seed (131); add (k); }
        { K k ("Song - Deep Water", "Song"); kik (k, -5, .5f, .15f, .2f, 3500); hats (k, .2f, .35f, .4f, .35f); songToms (k); song (k, .8f, .35f, 2);
          k.p (kick, four).p (closedHat, "- . o -?60 - . o . - x?30 o -?50 - . o x?40").p (rim, ". . . . . . x . . . . . . o/2:2 . .").v (rim, pid::sCutoff, 4000).p (openHat, ". . . . . . . . . . x/2:2 . . . . .")
           .lk (rim, 7, lkDecay, .6f).alt (1, rim, ". . x . . . . . . x . . . . . o").chain ("AAAB", 8).rumble (.65f, .85f, 120, .25f, .8f).g (pid::humanize, .2f).seed (137); add (k); }
        { K k ("Song - Furnace", "Song"); kik (k, -3, .4f, .55f, .7f, 5500); hats (k, .13f, .6f); songToms (k); song (k, .5f, .65f, 1);
          k.p (kick, four).p (snare, ". . . . X . . . . . . . X . . x*3/4:4").v (snare, pid::sDrive, .5f).v (snare, pid::sLevel, .45f).p (closedHat, "X x?80 x x X x x?70 x X x x x?60 X x x x*2?40").p (openHat, ". . x . . . x . . . x . . . X .").p (tomMid, ". . . o/2:2 . . . . . . . o/4:4 . . . .")
           .alt (1, snare, ". . . . X . . x . . x . X . . .").chain ("AAAB", 2).rumble (.35f, .35f, 180, .75f, .65f).g (pid::humanize, .1f).seed (139); add (k); }
        { K k ("Song - Paper Moon", "Song"); kik (k, -2, .38f, .35f, .15f, 8000); hats (k, .11f, .7f, .25f, .65f); songToms (k); song (k, .7f, .4f, 1);
          k.p (kick, four).p (rim, "x . . o . . x . . . o . . x . .").v (rim, pid::sLevel, .42f).p (closedHat, ". x?80 . x . x . x?70 . x . x?60 . x . x").p (openHat, ". . o . . . o . . . o . . . x .").p (clap, ". . . . . . . . . . . . x/!fill . . .")
           .alt (1, clap, back).alt (2, rim, "x . x . . x . x . . x . x . . x").chain ("AABBAC", 4).lk (rim, 4, lkTune, 5).lk (rim, 11, lkTune, -2).g (pid::swing, .15f).g (pid::humanize, .15f).seed (149); add (k); }
        { K k ("Song - Tunnel Vision", "Song"); kik (k, -4, .44f, .3f, .35f); hats (k, .14f, .5f); songToms (k); song (k, .85f, .3f, 2);
          k.p (kick, four).p (closedHat, "x - o - x o?60 - o x - o").len (closedHat, 11).p (openHat, ". . x . . .").len (openHat, 6).p (tomHigh, "o?70 . . . . -?60 . . .").len (tomHigh, 9).p (clap, ". . . . . . . . . . . . x/2:2 . . .")
           .rumble (.5f, .65f, 130, .4f, .8f).g (pid::humanize, .12f).seed (151); add (k); }
        { K k ("Song - Last Platform", "Song"); kik (k, -3, .46f, .3f, .3f); hats (k, .17f, .5f, .32f); songToms (k); song (k, .6f, .5f, 2);
          k.p (kick, four).p (clap, ". . . . X?90 . . . . . . . X . . .").p (closedHat, "x>6 - o>12 x?50 x>6 - o>12 -?60 x>6 - o>12 x?40 x>6 - o>12 -").p (openHat, ". . x>8 . . . x>8 . . . x>8 . . . x>8 .").p (tomLow, ". . . . . . . . . . . . . . o/4:4 o/4:4").p (cymbal, "x/1st . . . . . . . . . . . . . . .").v (cymbal, pid::sLevel, .3f)
           .alt (1, clap, "~").alt (2, openHat, "x . x . . . x . x . x . . . x .").chain ("BAAC", 8).g (pid::swing, .12f).g (pid::humanize, .18f).rumble (.4f, .5f, 140, .4f, .72f).seed (157); add (k); }
