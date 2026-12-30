using System;
using System.IO;
using Windward;

// Engine-independent integration check. Runs the real C# data reader and
// native desktop plugin, including the same press/hold sequence as bridge.mjs.
static class UnityMotion
{
    static VoyageState s;
    static Climate weather;
    static void Expect(bool ok, string label)
    {
        if (!ok) throw new InvalidOperationException(label);
    }
    static void Tick(double dt, Keys held = Keys.None, Keys pressed = Keys.None, int goal = -1)
    {
        s.Step(dt, held, pressed, goal, 0, 1, 0, 0, 0, 0, weather, Orbit.Home);
        for (int i = 0; i < s.Pieces + 8 * s.PieceCount; ++i)
            Expect(!float.IsInfinity(s.Data[i]) && !float.IsNaN(s.Data[i]), "finite state");
    }
    static void Main(string[] args)
    {
        using (var file = File.OpenRead(
                   args.Length > 0
                       ? args[0]
                       : "Unity/Assets/StreamingAssets/FirstSea.bytes")) using (var reader = new BinaryReader(file))
        {
            s = new VoyageState(reader);
            weather = new Climate(reader);
        }
        Expect(s.Atlas[0] == 50000 && s.Names[s.Number("loopNode")] == "RescueLoop", "map and crew");
        var eyes = new Orbit { Mode = Orbit.Eyes, Zoom = 1 };
        for (int cut = 0; cut < 3; cut++)
        {
            Tick(.16, Keys.None, Keys.Attack | (cut == 0 ? Keys.Sword : Keys.None));
            s.Read(eyes);
            Expect(s.Number("cut") == cut && s["cutPhase"] > 0 && s["cutPhase"] < .4f, "blade phase");
            Expect(s.Is("firstPerson") && s.Data[s.Part(1) + 6] == 0 && s.Data[s.Part(9) + 6] > 0, "hands");
            Tick(.4);
            Tick(.24);
        }
        Tick(.06, Keys.None, Keys.Pistol | Keys.Attack);
        s.Read(eyes);
        Expect(s["pistolKick"] > .65f, "kick");
        s.Read(Orbit.Home);
        Expect(!s.Is("firstPerson") && s.Data[s.Part(1) + 6] > 0, "restore chase view");
        Tick(.46);
        Expect(Math.Abs(s["pistolKick"]) < .06f, "recover");
        s.Reset(0);
        Tick(.4, Keys.Forward | Keys.Run, Keys.Forward);
        Tick(.5, Keys.Forward | Keys.Run, Keys.Action);
        Expect(s.Location == Passage.Jump, "jump");
        Tick(.5);
        Tick(.5);
        Expect(s.Location == Passage.Swim && s.Number("nearby") == -1, "swimming");
        for (int i = 0; i < 72 && !s.Is("ropeReady"); i++)
            Tick(.1, Keys.Back);
        Expect(s.Is("ropeReady") && s["paid"] >= .99f, "line deployed");
        Tick(.2, Keys.None, Keys.Use);
        Expect(s.Location == Passage.Climb && s["boarding"] > 0, "grab");
        for (int i = 0; i < 8; i++)
            Tick(.5);
        Expect(s.Location == Passage.Deck && s["paid"] == 0, "board");
        s.Reset(0);
        Tick(.1, Keys.None, Keys.None, 1);
        for (int i = 0; i < 12 && s.Station != 1; i++)
            Tick(.3);
        Expect(s.Station == 1, "sheets");
        Tick(.5, Keys.None, Keys.Action);
        for (int i = 0; i < 4; i++)
            Tick(.5);
        Expect(s["canvas"] == 1, "set sail");
        Tick(.5, Keys.None, Keys.Action);
        for (int i = 0; i < 5; i++)
            Tick(.5);
        Expect(s["canvas"] == 0, "furl sail");
        var source = new float[3 * 4097];
        var target = new float[source.Length];
        source[1] = source[source.Length - 2] = 12;
        s.Shape(0, source, target);
        Expect(target[1] == target[target.Length - 2] && source[1] == 12 && target[1] != 12, "cloth chunks");
        Console.WriteLine("C# and desktop plugin: {0} nodes, both views, cuts, kick, jumping, swimming, " +
                          "rescue and furling OK",
                          s.Names.Length);
    }
}
