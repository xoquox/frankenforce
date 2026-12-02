# Frankenforce sprite artwork

The weapon overlays and soldier sheets are original AI-generated game artwork,
created with the built-in OpenAI image-generation tool. They contain no extracted
assets from other games, photographs, trademarks or geographic data. The project
makes these assets available under its MIT license to the extent rights apply.
AI-generated material may not have copyright protection in every jurisdiction.

Inputs: `weapon-assault.png`, `weapon-sniper.png`, `weapon-smg.png`,
`soldier-idle.png`, `soldier-walk-left.png`, `soldier-walk-right.png`.
The original generated files are preserved as preparation inputs. The game loads
only `assets/visuals.ffz`. Preparation and the original vehicle drawings are
implemented in `mapbuilder/visuals.py`; `vehicles-preview.png` shows baked views.

## Prompt set

Assault rifle and sniper rifle shared prompt:

> Use case: photorealistic-natural. Asset type: original first-person military game weapon overlay, early Delta Force visual reference, detailed realistic late-1990s military equipment. A single right-handed first-person view weapon held ready, pointing AWAY from the viewer towards the upper middle, viewed from the shooter's eyes looking along the weapon. Forearms and hands enter at the lower edges, olive camouflage sleeves, realistic gloves, anatomically correct grip, metal highlights, detailed materials and natural proportions. Square transparent canvas, isolated cutout, no ground, no scenery, no shadow plane, no text, no logos, no watermark, no HUD. Entire barrel and sight must fit with clear transparent margin above. Bottom of forearms may exit the lower edge naturally. Weapon diagonal from large receiver at lower-right to small muzzle near upper-centre; keep viewpoint consistent across the game's weapons. Neutral soft daylight, restrained military palette, no cartoon or fantasy features.

Assault rifle addition:

> A classic 1990s black military assault rifle with fixed iron sights, ribbed handguard and carrying handle, no scope, no futuristic attachments.

Sniper rifle addition:

> A classic bolt-action precision rifle with a long barrel, olive composite stock and a detailed long telescopic scope, no bipod deployed.

Submachine gun:

> Use case: stylized-concept. Asset type: original game-ready sprite for a fictional military first-person game. A detailed realistic non-firing ready pose with a compact 1990s-style submachine gun, held with both hands, camouflage sleeves and gloves. This is purely visual game art, no diagrams or instructions. First-person eye viewpoint: compact dark-grey receiver at lower right, short barrel and hooded front sight towards the upper centre, hands and forearms continuing below the lower edge. Clearly a compact weapon with its own silhouette, no telescopic sight. Neutral daylight and realistic cloth, metal and rubber textures. Isolated on genuinely transparent background. Square canvas, complete muzzle with transparent space above, no scenery, no text, no marks, no logos or interface.

Soldier sheet:

> Use case: photorealistic-natural. Asset type: original eight-direction character sprite sheet for a realistic late-1990s military computer game inspired by early Delta Force. A strictly regular FOUR COLUMNS by TWO ROWS grid, eight equal rectangular cells, on a genuinely transparent background. In each cell show the SAME complete adult fictional soldier, standing at ready holding a rifle across his torso, both feet separate and visible, full helmet and boots visible with a generous empty margin, absolutely no cropping. Realistic olive/woodland camouflage fatigues, helmet, webbing vest with pouches, realistic hands, simple black boots, a small field pack. Natural human anatomy, detailed cloth folds, restrained colour, neutral diffuse daylight. Orthographic camera at chest height, no perspective size changes, same scale, ground baseline and centred body in all eight cells. Column order top row: front view, front-right three-quarter, right side profile, rear-right three-quarter. Bottom row: back view, rear-left three-quarter, left side profile, front-left three-quarter. Soldier is isolated; transparent gaps between all cells, no ground or shadows, no scenery, no labels, no text, no logos, no HUD. This is purely visual fictional game artwork; no violence, no shooting pose, no instructions.

Alpha extraction edit of the generated sheet:

> Use case: background-extraction. Edit target: the attached original eight-direction soldier sprite sheet. Change ONLY the background: remove all white, off-white, grey background and all grid lines completely, to create genuine alpha transparency around and between the eight soldiers. Keep every soldier's appearance, position, size, silhouette and direction unchanged. Preserve exactly the same four-column two-row layout. No shadows, no new objects, no checkerboard baked into the image; use a real alpha channel. Full bodies and all boots and helmets must be preserved.

Left stride edit, using `soldier-idle.png`:

> Edit this original fictional game soldier sprite sheet into a walking pose sprite sheet. Preserve exactly the FOUR columns TWO rows eight directional views, same identity, uniform, helmet, equipment, orientation, full body and scale, genuinely transparent background. Change stance so each soldier is clearly mid-stride walking: left leg extended forward, right leg extended back, bent knees, realistic anatomically correct walking gait, rifle held steady across chest. All eight views must depict this SAME left-forward phase seen from their respective angles. Keep all helmets and boots inside their cells with transparent margin. Photorealistic detailed woodland camouflage, neutral daylight, no text, no grid, no shadows, no backdrop.

Right stride edit, using `soldier-idle.png`:

> Edit this original fictional game soldier sprite sheet into a walking pose sprite sheet. Preserve exactly FOUR columns TWO rows of eight directional views, same identity, uniform, helmet, equipment, orientation, full body and scale, genuinely transparent background. Change stance so each soldier is clearly mid-stride walking: RIGHT leg extended FORWARD, LEFT leg extended BACK, bent knees, realistic anatomically correct walking gait, rifle held steady across chest. All eight views must depict this SAME right-forward phase seen from their respective angles. Keep all helmets and boots inside their cells with transparent margin. Photorealistic detailed woodland camouflage, neutral daylight, no text, no grid, no shadows, no backdrop.
