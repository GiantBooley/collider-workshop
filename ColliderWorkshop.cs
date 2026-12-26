using System.Collections;
using System.Collections.Generic;
using System.IO;
using UnityEngine;
using UnityEditor;
using UnityEditor.SceneManagement;
using System.Linq;
using System.Diagnostics;

public class ColliderWorkshop : MonoBehaviour {
	public static string executablePath = Path.Combine(Application.dataPath, "ColliderWorkshop", "ColliderWorkshop");
	/*

serial v4 specification
{
	"projectAssetsPath": "x/Assets",
	"sprites": [
		{
			"objectPaths": ["Terrain/rock", "Terrain/rock (1)"],
			"texturePath": "Sprites/rock.png",
			"rectMinX": 0,
			"rectMinY": 0,
			"rectMaxX": 1024,
			"rectMaxY": 1024,
			"pixelsPerUnit": 100.0,
			"colliders": [
				{
					"xPositions": [],
					"yPositions": [],
					"physicsMaterialAssetPath": "GOIWBF Level Tools/...",
					"soundMaterial": 4,
					"isCustomHitSound": false,
					"customHitSoundName": "Pumpkin",
					"isSolid": false,
					"r": 126,
					"g": 126,
					"b": 126
				}
				...
			]
		}
		...
	],
	"customHitSounds": [
		{
			"name": "Pumpkin",
			"hardHits": [],
			"hits": [],
			"scrapes": []
		}
		...
	],
	"physicsMaterials": [
		"assetPath": "GOIWBF Level Tools/...",
		"friction": 10.0,
		"bounciness": 0.0
	]
}

	*/

	[System.Serializable]
	private class CWCollider {
		public List<float> xPositions;
		public List<float> yPositions;
		public string physicsMaterialAssetPath;
		public int soundMaterial;
		public bool isCustomHitSound;
		public string customHitSoundName;
		public bool isSolid;
		public int r;
		public int g;
		public int b;
	}
	[System.Serializable]
	private class CWSprite {
		public List<string> objectPaths;
		public string texturePath;
		public float rectMinX;
		public float rectMinY;
		public float rectMaxX;
		public float rectMaxY;
		public float pixelsPerUnit;
		public List<CWCollider> colliders;
	}
	[System.Serializable]
	private class CWCustomHitSound {
		public string name;
		public List<string> hardHits;
		public List<string> hits;
		public List<string> scrapes;
	}
	[System.Serializable]
	private class CWPhysicsMaterial {
		public string assetPath;
		public float friction;
		public float bounciness;
	}
	[System.Serializable]
	private class CWSerial {
		public string projectAssetsPath;
		public List<CWSprite> sprites;
		public List<CWCustomHitSound> customHitSounds;
		public List<CWPhysicsMaterial> physicsMaterials;
	}
	private static string GetGameObjectPath(GameObject obj) {
		string path = "/" + obj.name;
		while (obj.transform.parent != null) {
			obj = obj.transform.parent.gameObject;
			path = "/" + obj.name + path;
		}
		return path;
	}
	private static string RemoveAssetsFromPath(string path) {
		if (path.StartsWith("Assets/") || path.StartsWith("Assets\\")) {
			return path.Substring(7);
		}
		return path;
	}
	[MenuItem("Tools/Collider Workshop/Open with selected sprites")]
	private static void Serialize() {
		string projectAssetsPath = Application.dataPath;

		// get custom hit sounds
		CustomHitSoundProvider soundProvider = Object.FindObjectOfType<CustomHitSoundProvider>();
		List<CWCustomHitSound> customHitSounds = new List<CWCustomHitSound>();
		if (soundProvider != null) {
			foreach (CustomHitSound sound in soundProvider.hitSounds) {
				List<string> hardHitPaths = new List<string>();
				List<string> hitPaths = new List<string>();
				List<string> scrapePaths = new List<string>();
				foreach (AudioClip clip in sound.hardHits) {
					hardHitPaths.Add(RemoveAssetsFromPath(AssetDatabase.GetAssetPath(clip)));
				}
				foreach (AudioClip clip in sound.hits) {
					hitPaths.Add(RemoveAssetsFromPath(AssetDatabase.GetAssetPath(clip)));
				}
				foreach (AudioClip clip in sound.scrapes) {
					scrapePaths.Add(RemoveAssetsFromPath(AssetDatabase.GetAssetPath(clip)));
				}
				customHitSounds.Add(new CWCustomHitSound{
					name = sound.name,
					hardHits = hardHitPaths,
					hits = hitPaths,
					scrapes = scrapePaths
				});
			}
		}

		// get frictions
		PhysicsMaterial2D[] materials = AssetDatabase.FindAssets("t:PhysicsMaterial2D")
			.Select(guid => AssetDatabase.LoadAssetAtPath<PhysicsMaterial2D>(AssetDatabase.GUIDToAssetPath(guid)))
			.ToArray();
		List<CWPhysicsMaterial> physicsMaterials = new List<CWPhysicsMaterial>();
		foreach (PhysicsMaterial2D material in materials) {
			physicsMaterials.Add(new CWPhysicsMaterial{
				assetPath = RemoveAssetsFromPath(AssetDatabase.GetAssetPath(material)),
				friction = material.friction,
				bounciness = material.bounciness
			});
		}


		// add sprites
		SpriteRenderer[] spriteRenderers = Selection.gameObjects.Length > 0 ? Selection.gameObjects.SelectMany(go => go.GetComponentsInChildren<SpriteRenderer>()).ToArray() : Object.FindObjectsOfType<SpriteRenderer>();

		Dictionary<Sprite, List<string>> spritesToObjectPaths = new Dictionary<Sprite, List<string>>();
		foreach (SpriteRenderer sr in spriteRenderers) {
			if (sr.sprite == null) {
				continue;
			}
			string objectPath = GetGameObjectPath(sr.gameObject);

			if (spritesToObjectPaths.ContainsKey(sr.sprite)) {
				spritesToObjectPaths[sr.sprite].Add(objectPath);
			} else {
				List<string> value = new List<string>();
				value.Add(objectPath);
				spritesToObjectPaths.Add(sr.sprite, value);
			}
		}

		List<CWSprite> sprites = new List<CWSprite>();
		foreach (KeyValuePair<Sprite, List<string>> entry in spritesToObjectPaths) {
			// flip y axis by texture height
			float minY = entry.Key.rect.yMin;
			float maxY = entry.Key.rect.yMax;
			float originalMinY = minY;
			minY = entry.Key.texture.height - maxY;
			maxY = entry.Key.texture.height - originalMinY;

			sprites.Add(new CWSprite{
				objectPaths = entry.Value,
				texturePath = RemoveAssetsFromPath(AssetDatabase.GetAssetPath(entry.Key.texture)),
				rectMinX = entry.Key.rect.xMin,
				rectMinY = minY,
				rectMaxX = entry.Key.rect.xMax,
				rectMaxY = maxY,
				pixelsPerUnit = entry.Key.pixelsPerUnit
			});
		}
		CWSerial serialObject = new CWSerial{
			projectAssetsPath = projectAssetsPath,
			sprites = sprites,
			customHitSounds = customHitSounds,
			physicsMaterials = physicsMaterials
		};

		string serial = JsonUtility.ToJson(serialObject);

		// start process
		ProcessStartInfo startInfo = new ProcessStartInfo(executablePath);
		startInfo.RedirectStandardInput = true;
		startInfo.RedirectStandardOutput = true;
		startInfo.RedirectStandardError = true;
		startInfo.UseShellExecute = false;
		startInfo.CreateNoWindow = true;
		// fix for wayland
		if (startInfo.EnvironmentVariables.ContainsKey("XDG_SESSION_TYPE") && startInfo.EnvironmentVariables["XDG_SESSION_TYPE"] == "wayland") {
			startInfo.EnvironmentVariables["GDK_BACKEND"] = "wayland";
		}
		try {
			using (Process process = Process.Start(startInfo)) {
				process.StandardInput.Write(serial);
				process.StandardInput.Close();

				string output = process.StandardOutput.ReadToEnd();
				string error = process.StandardError.ReadToEnd();

				process.WaitForExit();
				if (!string.IsNullOrEmpty(output)) UnityEngine.Debug.Log(output);
				if (!string.IsNullOrEmpty(error)) UnityEngine.Debug.LogError(error);
			}
		} catch (System.Exception ex) {
			UnityEngine.Debug.LogError("Error when running collider workshop: " + ex.Message);
		}

		// write file
		/*StreamWriter writer = new StreamWriter("Assets/ColliderWorkshop/colliderworkshop.json", false);
		writer.WriteLine(serial);
		writer.Close();
		AssetDatabase.Refresh();
		UnityEngine.Debug.Log($"Saved collider workshop file: {sprites.Count} sprites");*/
	}

	private static void RemoveCollidersFromGameObject(GameObject g) {
		Collider2D[] colliders = g.GetComponents<Collider2D>();
		foreach (Collider2D collider in colliders) {
			DestroyImmediate(collider);
		}
		GroundCol[] groundCols = g.GetComponents<GroundCol>();
		foreach (GroundCol groundCol in groundCols) {
			DestroyImmediate(groundCol);
		}
		CustomGroundCol[] customGroundCols = g.GetComponents<CustomGroundCol>();
		foreach (CustomGroundCol customGroundCol in customGroundCols) {
			DestroyImmediate(customGroundCol);
		}
	}

	[MenuItem("Tools/Collider Workshop/Update scene")]
	private static void Deserialize() {
		try {
			using (StreamReader reader = new StreamReader("Assets/ColliderWorkshop/colliderworkshop_unity.json")) {
				string text = reader.ReadToEnd();

				CWSerial serialObject = JsonUtility.FromJson<CWSerial>(text);

				foreach (CWSprite sprite in serialObject.sprites) {
					foreach (string objectPath in sprite.objectPaths) {
						// Step 1: delete colliders already on sprite ================
						GameObject g = GameObject.Find(objectPath);

						RemoveCollidersFromGameObject(g);

						int childCount = g.transform.childCount;
						for (int j = childCount - 1; j >= 0; j--) {
							Transform child = g.transform.GetChild(j);
							RemoveCollidersFromGameObject(child.gameObject);

							if (child.GetComponents<Component>().Length <= 1) {
								DestroyImmediate(child.gameObject);
							}
						}

						// Step 2: add colliders =====================================
						int i = 1;
						foreach (CWCollider collider in sprite.colliders) {
							// create collider object
							GameObject go = new GameObject("Collider" + i);
							go.transform.SetParent(g.transform, false);
							go.layer = 10; // set to Terrain layer
							i++;

							// add PolygonCollider2D and set path
							PolygonCollider2D colliderComp = go.AddComponent<PolygonCollider2D>();
							List<Vector2> points = new List<Vector2>();
							for (int j = 0; j < collider.xPositions.Count; j++) {
								points.Add(new Vector2(collider.xPositions[j], collider.yPositions[j]));
							}
							colliderComp.SetPath(0, points);

							// set physics material 2d
							PhysicsMaterial2D mat = AssetDatabase.LoadAssetAtPath<PhysicsMaterial2D>("Assets/" + collider.physicsMaterialAssetPath);
							colliderComp.sharedMaterial = mat;

							// add GroundCol or CustomGroundCol
							if (collider.isCustomHitSound) {
								CustomGroundCol customGroundCol = go.AddComponent<CustomGroundCol>();
								customGroundCol.groundCol = new Color((float)collider.r / 255f, (float)collider.g / 255f, (float)collider.b / 255f);
								customGroundCol.material = collider.customHitSoundName;
								customGroundCol.isSolid = collider.isSolid;
							} else {
								GroundCol groundCol = go.AddComponent<GroundCol>();
								groundCol.groundCol = new Color((float)collider.r / 255f, (float)collider.g / 255f, (float)collider.b / 255f);
								groundCol.material = (GroundCol.SoundMaterial)collider.soundMaterial;
							}
						}
					}
				}
				EditorSceneManager.MarkSceneDirty(EditorSceneManager.GetActiveScene());
			}
		} catch (IOException) {
			UnityEngine.Debug.LogError("Failed to read collider workshop JSON file");
		}
	}
}
