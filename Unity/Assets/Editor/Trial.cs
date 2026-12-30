using System;
using UnityEditor;
using UnityEditor.SceneManagement;
using UnityEngine;
using UnityEngine.SceneManagement;

namespace Windward.Editor
{
    // Only an actual, licensed Play Mode run can produce the Bori/play OK log.
    [InitializeOnLoad]
    public static class Trial
    {
        const string Path = "Assets/Scenes/Voyage.unity";
        const string Running = "Windward.Trial.Running";
        const string Result = "Windward.Trial.Result";

        static Trial()
        {
            EditorApplication.playModeStateChanged += OnMode;
            EditorApplication.update += Check;
        }

        public static void ValidateScene()
        {
            Scene scene = EditorSceneManager.OpenPreviewScene(Path);
            try
            {
                GameObject[] roots = scene.GetRootGameObjects();
                if (roots.Length != 1 || !roots[0].TryGetComponent<BoriVoyage>(out var game) || !game.enabled)
                    throw new InvalidOperationException("Voyage.unity must contain one active BoriVoyage.");
                if (EditorBuildSettings.scenes.Length == 0 || EditorBuildSettings.scenes[0].path != Path ||
                    !EditorBuildSettings.scenes[0].enabled)
                    throw new InvalidOperationException("Voyage.unity is not the startup scene.");
                Debug.Log("Bori/scene OK: " + scene.path);
            }
            finally
            {
                EditorSceneManager.ClosePreviewScene(scene);
            }
        }

        public static void Run()
        {
            if (!Application.isBatchMode) throw new InvalidOperationException("Batch trial only");
            ValidateScene();
            EditorSceneManager.OpenScene(Path, OpenSceneMode.Single);
            SessionState.SetBool(Running, true);
            SessionState.SetInt(Result, 1);
            EditorApplication.EnterPlaymode();
        }

        static void Check()
        {
            if (!SessionState.GetBool(Running, false) || !EditorApplication.isPlaying || Time.frameCount < 8)
                return;
            var bori = UnityEngine.Object.FindFirstObjectByType<BoriVoyage>();
            if (bori != null && bori.State != null && bori.State["time"] > 0 &&
                bori.State.Location == Passage.Deck && UnityEngine.Object.FindFirstObjectByType<Ink>() != null)
            {
                Debug.Log($"Bori/play OK at {Time.frameCount} frames, voyage time {bori.State["time"]}");
                SessionState.SetInt(Result, 0);
            }
            else
                Debug.LogError("Bori/play failed at startup.");
            EditorApplication.ExitPlaymode();
        }

        static void OnMode(PlayModeStateChange mode)
        {
            if (!SessionState.GetBool(Running, false)) return;
            Debug.Log("Bori/play " + mode);
            if (mode != PlayModeStateChange.EnteredEditMode) return;
            SessionState.EraseBool(Running);
            EditorApplication.Exit(SessionState.GetInt(Result, 1));
        }
    }
}
