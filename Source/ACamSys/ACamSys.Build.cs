// Copyright Epic Games, Inc. All Rights Reserved.

using System.IO;
using System;
using UnrealBuildTool;

public class ACamSys : ModuleRules
{
	public ACamSys(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = ModuleRules.PCHUsageMode.UseExplicitOrSharedPCHs;
		// read value for sorting
		bool bUseSortedPriority = true;
		if (Target.ProjectFile != null)
		{
			string projectDir = Target.ProjectFile.Directory.FullName;
			string configPath = Path.Combine(projectDir, "Config", "DefaultEngine.ini");
			ExternalDependencies.Add(configPath);
			 bUseSortedPriority = ReadBoolFromIni(
				configPath,
				"/Script/ACamSys.ACSSettings",
				"bUseSortedPriority",
				true);
		}
		PublicDefinitions.Add($"USE_SORTED_PRIORITY={(bUseSortedPriority ? 1 : 0)}");
		
		PublicDependencyModuleNames.AddRange(
			new string[]
			{
				"Core", "Engine","DeveloperSettings"
				// ... add other public dependencies that you statically link with here ...
			}
			);
			
		PrivateDependencyModuleNames.AddRange(
			new string[]
			{
				"CoreUObject",
				"Engine",
				"Slate",
				"SlateCore",
				// ... add private dependencies that you statically link with here ...	
			}
			);
	}

	private static bool ReadBoolFromIni(string filePath, string section, string key, bool defaultValue)
	{
		if (!File.Exists(filePath))
		{
			return defaultValue;
		}
		bool bInsideSection = false;
		foreach (string rawLine in File.ReadAllLines(filePath))
		{
			string line = rawLine.Trim();
			if (line.Length == 0 || line.StartsWith(";") || line.StartsWith("#"))
			{
				continue;
			}

			if (line.StartsWith("[") && line.EndsWith("]"))
			{
				bInsideSection = string.Equals(line.Substring(1, line.Length - 2),
					section,
					StringComparison.OrdinalIgnoreCase);
				continue;
			}

			if (!bInsideSection)
			{
				continue;
			}

			int separator = line.IndexOf('=');
			if (separator < 0)
			{
				continue;
			}

			string currentKey = line.Substring(0, separator).Trim();
			string value = line.Substring(separator + 1).Trim();

			if (string.Equals(currentKey, key, StringComparison.OrdinalIgnoreCase))
			{
				return value.Equals("True", StringComparison.OrdinalIgnoreCase) || value == "1";
			}
		}
		return defaultValue;
	}
}
