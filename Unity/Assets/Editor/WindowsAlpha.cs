using System;
using System.IO;
using UnityEditor;
using UnityEditor.Build;
using UnityEditor.Build.Reporting;
using UnityEngine;

namespace Windward.Editor
{
    public static class WindowsAlpha
    {
        const BuildTarget Target = BuildTarget.StandaloneWindows64;
        const string Plugin = "Assets/Plugins/x86_64/BoriSea.dll";
        const string Sea = "Assets/StreamingAssets/FirstSea.bytes";
        const string Output = "Builds/Windows-x64";

        static void RequireFile(string path)
        {
            if (!File.Exists(path) || new FileInfo(path).Length == 0)
                throw new BuildFailedException("필수 파일을 찾지 못했습니다. " + path);
        }

        public static void CheckInputs()
        {
            Trial.ValidateScene();
            if (!BuildPipeline.IsBuildTargetSupported(BuildTargetGroup.Standalone, Target))
                throw new BuildFailedException("Unity Hub에서 Windows Build Support (Mono)를 설치하세요.");
            if (PlayerSettings.GetScriptingBackend(NamedBuildTarget.Standalone) != ScriptingImplementation.Mono2x)
                throw new BuildFailedException("Windows용 스크립팅 백엔드를 Mono로 설정하세요.");
            RequireFile(Plugin);
            RequireFile(Sea);
            var native = AssetImporter.GetAtPath(Plugin) as PluginImporter;
            if (native == null || !native.GetCompatibleWithPlatform(Target))
                throw new BuildFailedException("BoriSea.dll의 Windows x64 설정을 확인하세요.");
            if (Resources.Load<Font>("Fonts/NotoSansKR-Bold") == null)
                throw new BuildFailedException("한글 글꼴을 찾지 못했습니다.");
            foreach (string name in new[] { "Timber", "Soundings", "Spindrift", "TradeWinds", "Bilge" })
                if (Resources.Load<Shader>(name) == null)
                    throw new BuildFailedException(name + ".shader 파일을 찾지 못했습니다.");
            Debug.Log("Bori/inputs OK. Windows x64, Mono, Voyage, DLL, sea, font and shaders");
        }

        // Use the same entry point from the Unity menu and the Windows launcher.
        [MenuItem("Bori/Build Windows x64")]
        public static void Build()
        {
            CheckInputs();
            string folder = Path.GetFullPath(Output);
            Directory.CreateDirectory(folder);
            string exe = Path.Combine(folder, "Bori.exe");
            Debug.Log("Bori/build " + Application.unityVersion + " -> " + exe);
            var report = BuildPipeline.BuildPlayer(new BuildPlayerOptions
            {
                target = Target,
                targetGroup = BuildTargetGroup.Standalone,
                scenes = new[] { EditorBuildSettings.scenes[0].path },
                locationPathName = exe,
                options = BuildOptions.StrictMode | BuildOptions.CompressWithLz4
            });
            if (report == null || report.summary.result != BuildResult.Succeeded)
                throw new BuildFailedException("Windows 플레이어를 생성하지 못했습니다. Unity 빌드 로그를 확인하세요.");

            // A partial folder or an older executable is not a playable release.
            RequireFile(exe);
            RequireFile(Path.Combine(folder, "UnityPlayer.dll"));
            string data = Path.Combine(folder, "Bori_Data");
            RequireFile(Path.Combine(data, "Managed", "Assembly-CSharp.dll"));
            RequireFile(Path.Combine(data, "Plugins", "x86_64", "BoriSea.dll"));
            RequireFile(Path.Combine(data, "StreamingAssets", "FirstSea.bytes"));
            File.Copy("Assets/Resources/Fonts/OFL.txt", Path.Combine(folder, "NotoSansKR-OFL.txt"), true);
            Debug.Log($"Bori/player OK. {PlayerSettings.bundleVersion} {report.summary.totalSize} bytes");
        }
    }
}
