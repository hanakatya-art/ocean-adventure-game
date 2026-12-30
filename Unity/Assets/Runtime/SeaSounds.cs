using System;
using System.Collections.Generic;
using UnityEngine;

namespace Windward
{
    // Original one-shot Foley. Only synthesized if the sailor enables sound.
    // The plugin reports monotonic event counters so a slow frame cannot repeat a hit.
    sealed class SeaSounds : IDisposable
    {
        const int Rate = 22050;
        static readonly string[] Events = { "volleys", "enemyShots",  "hits",       "splashes",
                                            "swings",  "pistolShots", "hammerHits", "practiceHits",
                                            "strokes", "bites",       "landed",     "bells" };
        readonly Dictionary<string, AudioClip> clips = new Dictionary<string, AudioClip>();
        readonly int[] counts = new int[Events.Length];
        readonly AudioSource source;
        readonly System.Random noise = new System.Random(4129);
        float time, rush, stroke;
        bool climbing;

        public SeaSounds(Camera camera)
        {
            var listener = UnityEngine.Object.FindAnyObjectByType<AudioListener>();
            if (!listener) camera.gameObject.AddComponent<AudioListener>();
            source = camera.gameObject.AddComponent<AudioSource>();
            source.playOnAwake = false;
            source.spatialBlend = 0;
            source.volume = .7f;
            Make("broadside", 1.75f, 6400, 51, .77f, 154, .31f);
            Make("break", .84f, 2350, 104, .68f, 176, .23f);
            Make("wash", .52f, 4620, 618, .29f);
            Make("steel", .32f, 3780, 265, .23f);
            Make("flint", .48f, 7150, 88, .57f, 216, .19f);
            Make("hammer", .16f, 3930, 838, .25f, 430, .21f);
            Make("pump", .46f, 1760, 155, .095f, 122, .11f);
            Make("bite", .31f, 2440, 452, .15f, 603, .064f);
            Make("bell", 1.65f, 730, 125, .087f, 202, .17f, true);
            Make("leak", 1.21f, 1520, 479, .079f);
            Make("line", .17f, 821, 153, .21f, 142, .069f);
        }

        void Make(string name, float seconds, float high, float low, float volume, float resonance = 0,
                  float body = 0, bool bell = false)
        {
            int length = Mathf.RoundToInt(seconds * Rate);
            var samples = new float[length];
            float filtered = 0;
            for (int i = 0; i < length; ++i)
            {
                float p = (float)i / length, t = i / (float)Rate;
                float cutoff = low + (high - low) * Mathf.Exp(-p * 8);
                float blend = 1 - Mathf.Exp(-6.2831853f * cutoff / Rate);
                filtered += ((float)(2 * noise.NextDouble() - 1) - filtered) * blend;
                float signal = filtered * volume * Mathf.Exp(-p * 4.6f);
                if (resonance > 0)
                {
                    float x = 2 * Mathf.PI * t * resonance;
                    float impact =
                        bell ? Mathf.Sin(x) + .32f * Mathf.Sin(x * 1.936f) : Mathf.Sin(x * (1 - .47f * p));
                    signal += body * impact * Mathf.Exp(-p * (bell ? 4.8f : 8.6f));
                }
                samples[i] = signal * Mathf.Clamp01(t * 500) * Mathf.Clamp01((seconds - t) * 85);
            }
            var clip = AudioClip.Create(name, length, 1, Rate, false);
            clip.SetData(samples, 0);
            clips.Add(name, clip);
        }

        public void Update(VoyageState s, bool enabled)
        {
            source.mute = !enabled;
            if (time > s["time"]) rush = stroke = 0;
            time = s["time"];
            for (int i = 0; i < counts.Length; ++i)
            {
                int n = s.Number(Events[i]);
                bool play = n > counts[i];
                counts[i] = n;
                if (!enabled || !play) continue;
                string clip = i < 2    ? "broadside"
                              : i == 2 ? "break"
                              : i == 3 ? "wash"
                              : i == 4 ? "steel"
                              : i == 5 ? "flint"
                              : i < 8  ? "hammer"
                              : i == 8 ? "pump"
                              : i < 11 ? "bite"
                                       : "bell";
                source.PlayOneShot(clips[clip], i == 1 ? .64f : 1);
            }
            if (!enabled) return;
            if (s.Is("inside") && s.Is("ingress") && time >= rush)
            {
                source.PlayOneShot(clips["leak"]);
                rush = time + .42f;
            }
            bool grip = s.Location == Passage.Climb;
            if ((grip && (!climbing || time >= stroke)) ||
                (s.Location == Passage.Swim && s["moving"] > .32f && time >= stroke))
            {
                source.PlayOneShot(clips[grip ? "line" : "wash"], grip ? .73f : .31f);
                stroke = time + (grip ? .39f : .48f);
            }
            climbing = grip;
        }

        public void Dispose()
        {
            if (source) source.Stop();
            foreach (var clip in clips.Values)
                SeaKit.Release(clip);
        }
    }
}
