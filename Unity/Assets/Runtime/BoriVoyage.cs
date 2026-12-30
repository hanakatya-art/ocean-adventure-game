using System;
using System.IO;
using UnityEngine;

namespace Windward
{
    [DisallowMultipleComponent]
    public sealed class BoriVoyage : MonoBehaviour
    {
        const string LogKey = "Windward/Bori/Chapter";
        VoyageRenderer stage;
        Helm helm;
        ShipHud hud;
        SeaSounds sounds;
        GameObject cameraRig;
        string failure;
        bool dragging;
        Vector3 lastMouse;
        float dragDistance;

        public VoyageState State => stage?.State;

        // Unity Hub opens an untitled scene the first time a project is imported.
        [RuntimeInitializeOnLoadMethod(RuntimeInitializeLoadType.AfterSceneLoad)]
        static void OpenDefault()
        {
            var scene = UnityEngine.SceneManagement.SceneManager.GetActiveScene();
            if (scene.path.Length > 0 || FindAnyObjectByType<BoriVoyage>() != null) return;
            foreach (var camera in Camera.allCameras)
                camera.enabled = false;
            new GameObject("Bori Voyage").AddComponent<BoriVoyage>();
        }

        void Awake()
        {
            try
            {
                Application.targetFrameRate = 90;
                QualitySettings.antiAliasing = 4;
                QualitySettings.shadows = ShadowQuality.All;
                QualitySettings.shadowDistance = 93;
                cameraRig = SeaKit.Child("Bori camera", transform).gameObject;
                cameraRig.tag = "MainCamera";
                var camera = cameraRig.AddComponent<Camera>();
                stage = new VoyageRenderer(transform, camera);
                State.Reset(Mathf.Clamp(PlayerPrefs.GetInt(LogKey, 0), 0, 3));
                helm = new Helm(stage);
                hud = new ShipHud(stage, helm);
                stage.Present(helm.View, helm.Weather, helm.Minutes, 0, true);
                hud.Layout(Screen.width, Screen.height);
            }
            catch (Exception e)
            {
                failure = "항해를 시작할 수 없습니다.\n" +
                          (e is FileNotFoundException || e is DllNotFoundException
                               ? "FirstSea.bytes와 데스크톱 모듈을 확인하세요.\n"
                               : "") +
                          e.Message;
                Debug.LogException(e);
            }
        }

        void OnGUI()
        {
            if (failure != null) GUI.Box(new Rect(20, 20, Screen.width - 40, 128), failure);
        }

        void OnApplicationFocus(bool active)
        {
            if (!active)
            {
                dragging = false;
                ReleasePointer();
            }
        }

        static void ReleasePointer()
        {
            Cursor.lockState = CursorLockMode.None;
            Cursor.visible = true;
        }

        void OnDisable() { ReleasePointer(); }

        void OnDestroy()
        {
            sounds?.Dispose();
            hud?.Dispose();
            stage?.Dispose();
            if (cameraRig) SeaKit.Release(cameraRig);
        }

        void ReadPointer()
        {
            bool locked = helm.View.Mode == Orbit.Eyes && helm.Menu == null && !State.Is("lost") &&
                          Application.isFocused && !Input.GetKey(KeyCode.LeftAlt) &&
                          !Input.GetKey(KeyCode.RightAlt);
            if (locked)
            {
                dragging = false;
                Cursor.lockState = CursorLockMode.Locked;
                Cursor.visible = false;
                double gain = State.Is("scoped")          ? .27 * helm.View.Zoom
                              : State.Number("tool") == 2 ? .72
                                                          : 1.0;
                helm.View.Pan -= Input.GetAxisRaw("Mouse X") * .060 * gain;
                helm.View.Tilt =
                    Math.Clamp(helm.View.Tilt - Input.GetAxisRaw("Mouse Y") * .045 * gain, -1.38, 1.19);
                if (Input.GetMouseButtonDown(0)) helm.ClickWorld();
                helm.View.Zoom =
                    Math.Clamp(helm.View.Zoom * Math.Exp(-Input.mouseScrollDelta.y * .113), .66, 1.55);
                return;
            }
            if (Cursor.lockState == CursorLockMode.Locked) ReleasePointer();
            Vector3 cursor = Input.mousePosition;
            if (Input.GetMouseButtonDown(0) || Input.GetMouseButtonDown(1))
            {
                dragging = false;
                bool used = Input.GetMouseButtonDown(0) && hud.Click(cursor.x, Screen.height - cursor.y);
                if (used || helm.Frozen) return;
                if (helm.Menu != null)
                {
                    helm.Menu = null;
                    return;
                }
                dragging = true;
                lastMouse = cursor;
                dragDistance = 0;
            }
            if (dragging)
            {
                Vector3 delta = cursor - lastMouse;
                dragDistance += delta.magnitude;
                lastMouse = cursor;
                float gain = State.Is("scoped")          ? .27f * (float)helm.View.Zoom
                             : State.Number("tool") == 2 ? .72f
                                                         : 1;
                helm.View.Pan -= delta.x * .006 * gain;
                helm.View.Tilt = Math.Clamp(helm.View.Tilt - delta.y * .0045 * gain, -.82, 1.19);
                if (Input.GetMouseButtonUp(0) || Input.GetMouseButtonUp(1))
                {
                    dragging = false;
                    if (Input.GetMouseButtonUp(0) && dragDistance < 6) helm.ClickWorld();
                }
            }
            if (!helm.Frozen)
            {
                bool close = helm.View.CrewView;
                helm.View.Zoom = Math.Clamp(helm.View.Zoom * Math.Exp(-Input.mouseScrollDelta.y * .113),
                                            close ? .66 : .47, close ? 1.55 : 2.35);
            }
        }

        void Update()
        {
            if (failure != null) return;
            int chapter = State.Number("chapter");
            ReadPointer();
            Keys held = helm.ReadKeys();
            float dt = Mathf.Min(Time.unscaledDeltaTime, .25f);
            helm.Tick(dt, held);
            if (helm.Audio && sounds == null) sounds = new SeaSounds(stage.Camera);
            sounds?.Update(State, helm.Audio && !helm.Frozen);
            if (chapter != State.Number("chapter"))
            {
                PlayerPrefs.SetInt(LogKey, State.Number("chapter"));
                PlayerPrefs.Save();
            }
            hud.Layout(Screen.width, Screen.height);
        }
    }

    public sealed class Helm
    {
        readonly VoyageRenderer stage;
        readonly VoyageState state;
        public Orbit View = Orbit.Home;
        public Climate Weather;
        public float Minutes = 840;
        public int Sky;
        public bool Cycle, Hidden, Audio = true, Reflections = true;
        public string Menu;
        public Vector2? Mark;
        public bool Frozen => Menu == "pause" || Menu == "map";
        int goal = -1;
        Keys taps;

        static readonly KeyCode[] ActionKeys = { KeyCode.W,     KeyCode.S, KeyCode.A, KeyCode.D,
                                                 KeyCode.Space, KeyCode.E, KeyCode.F, KeyCode.LeftShift,
                                                 KeyCode.Q,     KeyCode.R, KeyCode.Z, KeyCode.X,
                                                 KeyCode.G,     KeyCode.J, KeyCode.Y, KeyCode.K,
                                                 KeyCode.None,  KeyCode.L };
        static readonly KeyCode[] OtherKeys = { KeyCode.Alpha0, KeyCode.Alpha1, KeyCode.Alpha2, KeyCode.Alpha3,
                                                KeyCode.Alpha4, KeyCode.Alpha5, KeyCode.Alpha6, KeyCode.Alpha7,
                                                KeyCode.Alpha8, KeyCode.Alpha9, KeyCode.O,      KeyCode.U,
                                                KeyCode.I,      KeyCode.C,      KeyCode.B,      KeyCode.V,
                                                KeyCode.M,      KeyCode.N,      KeyCode.T,      KeyCode.P,
                                                KeyCode.F2,     KeyCode.Escape, KeyCode.H,      KeyCode.Return,
                                                KeyCode.Home,   KeyCode.F11 };

        public Helm(VoyageRenderer renderer)
        {
            stage = renderer;
            state = renderer.State;
            Weather = stage.Weather[0];
        }

        public void Look(int mode)
        {
            View = Orbit.Home;
            View.Mode = mode;
            if (mode == 8)
            {
                Minutes = 1060;
                Cycle = false;
            }
        }

        public void Order(int place)
        {
            if (state.Location != Passage.Deck || state.Is("lost")) return;
            Look(View.Mode == Orbit.Eyes ? Orbit.Eyes : 0);
            goal = place;
            Menu = null;
        }

        public void ClickWorld()
        {
            if (state.Is("ropeReady"))
                Press(Keys.Use);
            else if (state.Is("tool"))
                Press(Keys.Attack);
            else if ((state.Station >= 3 && state.Station < 9) || state.Station == 12)
                Press(Keys.Action);
            else if (state.Number("nearby") >= 0)
                Press(Keys.Use);
        }

        public void Press(Keys action)
        {
            if (Frozen) return;
            if (action == Keys.Attack && state.Station == 1) action = Keys.Reef;
            if (state.Location == Passage.Deck)
            {
                if ((action & (Keys.Sword | Keys.Pistol | Keys.Glass)) != 0 && !View.CrewView) Look(0);
                if (action == Keys.Repair) Look(View.Mode == Orbit.Eyes ? Orbit.Eyes : 0);
            }
            taps |= action;
        }

        public void Objective()
        {
            if (state.Location != Passage.Deck) return;
            switch (state.Number("chapter"))
            {
            case 2:
                Order(13);
                return;
            case 1:
                if (state.Is("below"))
                    Order(10);
                else if (state.Is("atGate") && state.Is("anchorGoal"))
                    Press(Keys.Glass);
                else if (state["gateDistance"] <= state["gateRange"] || state.Is("anchorGoal"))
                    Order(2);
                else if (state["canvasGoal"] < .1f)
                {
                    if (state.Station == 1)
                        Press(Keys.Action);
                    else
                        Order(1);
                }
                else if (state.Station == 0)
                    Menu = "map";
                else
                    Order(0);
                return;
            default:
                Order(12);
                return;
            }
        }

        public void Command(KeyCode code)
        {
            if (code == KeyCode.F11)
            {
                Screen.fullScreen = !Screen.fullScreen;
                return;
            }
            if (code == KeyCode.F2)
            {
                Audio = !Audio;
                return;
            }
            if (code == KeyCode.Escape)
            {
                Menu = Menu != null ? null : "pause";
                return;
            }
            if (code == KeyCode.P)
            {
                Menu = Menu == "pause" ? null : "pause";
                return;
            }
            if (code == KeyCode.M)
            {
                Menu = Menu == "map" ? null : "map";
                return;
            }
            if (Frozen) return;
            Menu = null;
            if (code >= KeyCode.Alpha1 && code <= KeyCode.Alpha4)
            {
                Sky = code - KeyCode.Alpha1;
                return;
            }
            switch (code)
            {
            case KeyCode.Alpha0:
                Look(0);
                break;
            case KeyCode.Alpha5:
                Order(0);
                break;
            case KeyCode.Alpha6:
                Order(1);
                break;
            case KeyCode.Alpha7:
                Order(2);
                break;
            case KeyCode.Alpha8:
                Order(4);
                break;
            case KeyCode.Alpha9:
                Order(7);
                break;
            case KeyCode.O:
                Order(10);
                break;
            case KeyCode.U:
                Order(11);
                break;
            case KeyCode.I:
                Order(12);
                break;
            case KeyCode.Return:
                Objective();
                break;
            case KeyCode.C:
                Look(View.Mode >= 7 ? 0 : View.Mode + 1);
                break;
            case KeyCode.V:
                if (!View.CrewView)
                    Look(Orbit.Eyes);
                else
                    View.Mode = View.Mode == Orbit.Eyes ? 0 : Orbit.Eyes;
                break;
            case KeyCode.B:
                Look(View.Mode == 8 ? 0 : 8);
                break;
            case KeyCode.Home:
                Look(View.Mode);
                break;
            case KeyCode.N:
                Minutes = Minutes > 360 && Minutes < 1080 ? 0 : 840;
                Cycle = false;
                break;
            case KeyCode.T:
                Cycle = !Cycle;
                break;
            case KeyCode.H:
                Hidden = !Hidden;
                break;
            default:
                int bit = Array.IndexOf(ActionKeys, code);
                if (bit >= 0) Press((Keys)(1 << bit));
                break;
            }
        }

        public Keys ReadKeys()
        {
            foreach (KeyCode key in OtherKeys)
                if (Input.GetKeyDown(key)) Command(key);
            if (Frozen) return Keys.None;
            Keys held = Keys.None;
            for (int i = 0; i < ActionKeys.Length; ++i)
            {
                var code = ActionKeys[i];
                if (code == KeyCode.None) continue;
                var bit = (Keys)(1 << i);
                if (Input.GetKeyDown(code)) Press(bit);
                if (Input.GetKey(code)) held |= bit;
            }
            if (Input.GetKey(KeyCode.RightShift)) held |= Keys.Run;
            if (Input.GetKey(KeyCode.UpArrow)) held |= Keys.Forward;
            if (Input.GetKey(KeyCode.DownArrow)) held |= Keys.Back;
            if (Input.GetKey(KeyCode.LeftArrow)) held |= Keys.Left;
            if (Input.GetKey(KeyCode.RightArrow)) held |= Keys.Right;
            return held;
        }

        public void Tick(float dt, Keys held)
        {
            if (!Frozen)
            {
                Weather.Approach(stage.Weather[Sky], 1 - Mathf.Exp(-dt * 2.2f));
                if (Cycle) Minutes = Mathf.Repeat(Minutes + dt * 12, 1440);
                Transform camera = stage.Camera.transform;
                Vector3 dir = camera.forward, eye = camera.position;
                // Include the latest mouse delta when the shot and the turn
                // occur in the same frame.
                if (View.Mode == Orbit.Eyes ||
                    (View.Mode == 0 && state.Number("tool") == 2 && (taps & Keys.Attack) != 0))
                {
                    state.Read(View);
                    eye = VoyageRenderer.Point(state.Data, state.Eye);
                    dir = (VoyageRenderer.Point(state.Data, state.Focus) - eye).normalized;
                }
                int station = state.Station;
                float before = state["time"];
                state.Step(dt, held, taps, goal, dir.x, dir.z, dir.y, eye.x, eye.z, eye.y, Weather, View);
                if (View.Mode == Orbit.Eyes && state.Station >= 0 && station != state.Station)
                {
                    View.Pan = View.Tilt = 0;
                    state.Read(View);
                }
                if (before > state["time"])
                {
                    Look(0);
                    Hidden = false;
                    Mark = null;
                    state.Read(View);
                }
                stage.Present(View, Weather, Minutes, dt, false, Reflections);
            }
            goal = -1;
            taps = Keys.None;
        }
    }
}
