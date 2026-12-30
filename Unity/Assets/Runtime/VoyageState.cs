using System;
using System.Collections.Generic;
using System.IO;
using System.Runtime.InteropServices;

namespace Windward
{
    // The desktop plugin and the browser compile the same bridge.cpp. Coordinates
    // here are metres (bow, port, up). The renderer converts them only at its edge.
    [Flags]
    public enum Keys
    {
        None = 0,
        Forward = 1,
        Back = 2,
        Left = 4,
        Right = 8,
        Action = 16,
        Use = 32,
        Repair = 64,
        Run = 128,
        Release = 256,
        Restart = 512,
        Sword = 1024,
        Pistol = 2048,
        Glass = 4096,
        Attack = 8192,
        AutoTrim = 16384,
        Mast = 32768,
        Reef = 65536,
        Tack = 131072
    }

    public enum Passage
    {
        Deck,
        Jump,
        Swim,
        Climb,
        Land
    }

    public struct Climate
    {
        public float Waves, Clouds, Rain, Snow, Cyclone, Wind, Current, Fog;

        public Climate(BinaryReader r)
        {
            Waves = r.ReadSingle();
            Clouds = r.ReadSingle();
            Rain = r.ReadSingle();
            Snow = r.ReadSingle();
            Cyclone = r.ReadSingle();
            Wind = r.ReadSingle();
            Current = r.ReadSingle();
            Fog = r.ReadSingle();
        }

        public void Approach(Climate goal, float w)
        {
            Waves += (goal.Waves - Waves) * w;
            Clouds += (goal.Clouds - Clouds) * w;
            Rain += (goal.Rain - Rain) * w;
            Snow += (goal.Snow - Snow) * w;
            Cyclone += (goal.Cyclone - Cyclone) * w;
            Wind += (goal.Wind - Wind) * w;
            Current += (goal.Current - Current) * w;
            Fog += (goal.Fog - Fog) * w;
        }
    }

    public struct Orbit
    {
        public const int Eyes = 9;
        public int Mode;
        public bool CrewView => Mode == 0 || Mode == Eyes;
        public double Pan, Tilt, Zoom;
        public static Orbit Home => new Orbit { Zoom = 1 };
    }

    public sealed class VoyageState
    {
        const string Library = "BoriSea";
        const CallingConvention Cdecl = CallingConvention.Cdecl;
        [DllImport(Library, CallingConvention = Cdecl)]
        static extern IntPtr chartPtr();
        [DllImport(Library, CallingConvention = Cdecl)]
        static extern void start();
        [DllImport(Library, CallingConvention = Cdecl)]
        static extern void restoreLog(int chapter);
        [DllImport(Library, CallingConvention = Cdecl)]
        static extern IntPtr label(int i);
        [DllImport(Library, CallingConvention = Cdecl)]
        static extern IntPtr part(int i);
        [DllImport(Library, CallingConvention = Cdecl)]
        static extern IntPtr buffer();
        [DllImport(Library, CallingConvention = Cdecl)]
        static extern IntPtr atlas();
        [DllImport(Library, CallingConvention = Cdecl)]
        static extern IntPtr clothPtr();
        [DllImport(Library, CallingConvention = Cdecl)]
        static extern int clothSize();
        [DllImport(Library, CallingConvention = Cdecl)]
        static extern void deform(int yard, int count);
        [DllImport(Library, CallingConvention = Cdecl)]
        static extern int frame(int mode, double pan, double tilt, double zoom);
        [DllImport(Library, CallingConvention = Cdecl)]
        static extern void advance(double dt, int held, int taps, int goal, double x, double y, double z, double ex,
                                   double ey, double ez, double waves, double wind, double cyclone, double current);

        readonly Dictionary<string, int> fields = new Dictionary<string, int>(StringComparer.Ordinal);
        readonly IntPtr values, cloth;
        readonly int capacity;
        public readonly string[] Names;
        public readonly float[] Data = new float[8192];
        public readonly float[] Atlas;
        public readonly int Ship, Enemy, Body, Islands, Gate, Bell, Origin, Current, Leaks, Parts;
        public readonly int Eye, Focus, Muzzle, EnemyMuzzle, Stations, Dots;
        public int Shots { get; private set; }
        public int Pieces { get; private set; }
        public int PieceCount => (int)Data[Pieces - 1];
        public int ShotCount => (int)Data[Shots - 1];
        public float this[string name] => Data[fields[name]];
        public int Number(string name) => (int)this[name];
        public bool Is(string name) => this[name] != 0;
        public int Station => Number("station");
        public Passage Location => (Passage)Number("passage");
        public int Part(int i) => Parts + i * 9;
        public const int ChartBytes = 2 * 1024 * 1024;

        // One native world per process. All calls, including cloth updates, are
        // made on Unity's main thread. The state buffer is reused each tick.
        public VoyageState(BinaryReader reader)
        {
            if (reader.ReadUInt64() != 0x0941455349524f42UL || reader.ReadInt32() != ChartBytes)
                throw new InvalidDataException("해역 자료가 맞지 않습니다.");
            var bytes = reader.ReadBytes(ChartBytes);
            if (bytes.Length != ChartBytes) throw new EndOfStreamException();
            Marshal.Copy(bytes, 0, chartPtr(), bytes.Length);
            start();

            var map = atlas();
            Marshal.Copy(map, Data, 0, 2);
            int width = (int)Math.Round(2 * Data[0] / Data[1]);
            if (width != 25) throw new InvalidDataException("해도 크기가 맞지 않습니다.");
            Atlas = new float[2 + width * width * 4];
            Marshal.Copy(map, Atlas, 0, Atlas.Length);
            values = buffer();
            cloth = clothPtr();
            capacity = clothSize();
            frame(0, 0, 0, 1);
            for (int i = 0; i < 192; ++i)
            {
                var address = label(i);
                if (address == IntPtr.Zero) break;
                fields.Add(Marshal.PtrToStringAnsi(address), i);
            }
            Marshal.Copy(values, Data, 0, fields.Count);
            Names = new string[Number("limbCount") + Number("gearCount") + Number("raiderCount")];
            for (int i = 0; i < Names.Length; ++i)
                Names[i] = Marshal.PtrToStringAnsi(part(i));
            Ship = fields.Count;
            Enemy = Ship + 9;
            Body = Enemy + 9;
            Islands = Body + 9;
            Gate = Islands + 9;
            Bell = Gate + 9;
            Origin = Bell + 9;
            Current = Origin + 3;
            Leaks = Current + 3;
            Parts = Leaks + 10;
            Eye = Part(Names.Length);
            Focus = Eye + 3;
            Muzzle = Focus + 3;
            EnemyMuzzle = Muzzle + 3;
            Stations = EnemyMuzzle + 3;
            Dots = Stations + Number("stationCount") * 3;
            Read(Orbit.Home);
        }

        public void Reset(int chapter)
        {
            start();
            restoreLog(chapter);
            Read(Orbit.Home);
        }

        public void Read(Orbit view)
        {
            int length = frame(view.Mode, view.Pan, view.Tilt, view.Zoom);
            if (length < Dots + 2 || length > Data.Length)
                throw new InvalidDataException("항해 데이터 길이가 맞지 않습니다.");
            Marshal.Copy(values, Data, 0, length);
            Shots = Dots + 3 * Number("dotCount") + 1;
            Pieces = Shots + 7 * ShotCount + 1;
            if (Pieces + 8 * PieceCount != length)
                throw new InvalidDataException("선박 부품과 동작 데이터가 맞지 않습니다.");
        }

        public void Step(double seconds, Keys held, Keys taps, int goal, double x, double y, double z, double ex,
                         double ey, double ez, Climate weather, Orbit view)
        {
            advance(seconds, (int)held, (int)taps, goal, x, y, z, ex, ey, ez, weather.Waves, weather.Wind,
                    weather.Cyclone, weather.Current);
            Read(view);
        }

        // Always deform a copy of the rest pose, never the previous frame.
        public void Shape(int yard, float[] rest, float[] result)
        {
            if (rest.Length != result.Length || rest.Length % 3 != 0)
                throw new InvalidDataException("돛 정점 수가 맞지 않습니다.");
            for (int i = 0; i < rest.Length; i += capacity)
            {
                int count = Math.Min(capacity, rest.Length - i);
                Marshal.Copy(rest, i, cloth, count);
                deform(yard, count);
                Marshal.Copy(cloth, result, i, count);
            }
        }
    }
}
