use crate::catalog::Index;
use serde::Serialize;

struct Observation {
    source: &'static str,
    edited_archive: &'static str,
    entries: &'static [(usize, &'static str)],
    family: &'static str,
    mission: &'static str,
    consumer: &'static str,
    observed: &'static str,
    limits: &'static str,
}

const OBSERVATIONS: &[Observation] = &[
    Observation {
        source: "BIN/ETC/START.EMI",
        edited_archive: "85406bbcf1b2a9afd798f4eef0378997afb0106b5fa8a42f55609e5a2373c246",
        entries: &[(
            9,
            "c1ebc1edb5d6192047add73040de30a579ea9a022e2ebf656b1978c317259667",
        )],
        family: "save-icon",
        mission: "call 0x801ef27c and memory-card directory read",
        consumer: "START save-header producer, SHOP mode 0x13",
        observed: "A 556-byte source range at 0x801efe68 produced SC headers with identical bytes 0..95. Each of three displayed frames changed 15 pixels.",
        limits: "Host calls and disposable saves. No guest save or BIOS timing observation.",
    },
    Observation {
        source: "BIN/ETC/DEMO.EMI",
        edited_archive: "9dc0e8617c535796c1db0d5bfdd188a98ee482df48d4ee2f8a2adc3a52d178e5",
        entries: &[(
            7,
            "5dad896b794c771689e633af5fdb41fd021ee2b90f3a89ac63c0c193ab9c8dc4",
        )],
        family: "system-screen",
        mission: "opening replay, frame 280 after a 1430-frame boot",
        consumer: "GAME title rectangle table",
        observed: "The title palette changed 2208 pixels.",
        limits: "Opening logo only.",
    },
    Observation {
        source: "BIN/ETC/FIRST.EMI",
        edited_archive: "e873287b0cca84e311ea5a926518d239c82b61b48d655c14b7066bf6fbc483fa",
        entries: &[(
            3,
            "32cc90058b3e2d3b0815ec05d8ebb6731065192e3e9ea6793f96069ad5927b8c",
        )],
        family: "font",
        mission: "opening replay, frame 1328 after boot",
        consumer: "Naming screen text renderer",
        observed: "The glyph edit changed 156 pixels.",
        limits: "Visible name-entry glyphs only.",
    },
    Observation {
        source: "BIN/ETC/START.EMI",
        edited_archive: "e81b36091a0a195ffd65e4de083e5ea673fb0d67273d417260bc2c44540df954",
        entries: &[(
            3,
            "b7a4845355ec32206664d0290ee9cee6906ae1bc14c50db5ebc295d5d2a14b04",
        )],
        family: "portrait",
        mission: "opening replay, frame 1328 after boot",
        consumer: "Naming screen portrait",
        observed: "The later START upload changed one 8 by 8 patch.",
        limits: "The selected portrait only.",
    },
    Observation {
        source: "BIN/ETC/FIRST.EMI",
        edited_archive: "6fcc35879865b21b9216057e233e3f6a918e1c6b1f2f3604818229053a5e3e64",
        entries: &[(
            3,
            "7806450a488fdfb689d7c7d0599bc937c779622b83c92826330b1ef3940e3ba4",
        )],
        family: "interface",
        mission: "opening replay, frames 280, 1328 and 2868 after boot",
        consumer: "Hand sprite at UV (204,156), CLUT 0x7802",
        observed: "The 24 by 12 cursor edit changed 0, 231 and 0 pixels.",
        limits: "Naming screen only.",
    },
    Observation {
        source: "BIN/ETC/FIRST.EMI",
        edited_archive: "9098f7cabad7ba5e083c00c1497ee26cc22dff9807f31be6c399fe7f1d98eb81",
        entries: &[(
            3,
            "2122bacf7434cbf4128096d1b21ff07f7ce2250428a4acfc81e6a12468b11ae7",
        )],
        family: "interface",
        mission: "battle replay to frame 2300 and attack replay at 260, 750 and 1440",
        consumer: "BATTLE HUD strips from the resident FIRST page",
        observed: "Two passes agreed. The first eight checkpoints matched the original. The HUD changed 170 pixels. The next differences were 170, 110 and 0 as the numbers cleared. Cycle counts matched.",
        limits: "The strip edit covers small and large numbers and labels together. Other result selectors remain unobserved.",
    },
    Observation {
        source: "BIN/WORLD00/AREA024.EMI",
        edited_archive: "8b32ab771fdc325702374067507d78e4bd030890b5c22527f95aa3956e894dbc",
        entries: &[(
            6,
            "fcdfe593c83bdfaff945b89190fa7d0dcd7f544e3dcb34b5ad0b724a0b1b1389",
        )],
        family: "npc",
        mission: "opening replay, frame 2868 after boot",
        consumer: "Mine field actors",
        observed: "The actor palette changed 99 visible pixels.",
        limits: "Observed with the simultaneous terrain edit.",
    },
    Observation {
        source: "BIN/WORLD00/AREA024.EMI",
        edited_archive: "8b32ab771fdc325702374067507d78e4bd030890b5c22527f95aa3956e894dbc",
        entries: &[
            (
                7,
                "f12383c5ce3399572dafc159375e37add8acc6eeda24444dcb9043a5febe3034",
            ),
            (
                8,
                "b7c480985dc0cf85593e61afad9cf225e80d229beb0395ae2668db50a3934eae",
            ),
        ],
        family: "area-terrain",
        mission: "opening replay, frame 2868 after boot",
        consumer: "Mine terrain",
        observed: "Edited indices and palette changed 318 terrain pixels.",
        limits: "Visible mine surfaces only.",
    },
    Observation {
        source: "BIN/WORLD00/AREA024.EMI",
        edited_archive: "8b32ab771fdc325702374067507d78e4bd030890b5c22527f95aa3956e894dbc",
        entries: &[(
            6,
            "fcdfe593c83bdfaff945b89190fa7d0dcd7f544e3dcb34b5ad0b724a0b1b1389",
        )],
        family: "boss",
        mission: "battle replay, frame 2300",
        consumer: "BOSS001 with host AREA024",
        observed: "The host palette changed 65 pixels on Mogu. 311 terrain pixels also changed.",
        limits: "First Gary and Mogu battle only.",
    },
    Observation {
        source: "BIN/WORLD00/AREA016.EMI",
        edited_archive: "64bd5db38d2ece35ec0687be813eeeddb113f8f0b10a918489bec25fb70e4710",
        entries: &[(
            7,
            "5348d28e1bcf1c1d14bf2475cb5b88e6877c0a54695ea5bd2ce8818b89ae0633",
        )],
        family: "world-map",
        mission: "365-frame forced transition and movement replay at 18, 71 and 146",
        consumer: "Yraall marker",
        observed: "The 8 by 8 patch stayed at (24,24). The original MoveImage source advanced after 16 video frames.",
        limits: "Forced transition. Other maps and entry conditions remain unobserved.",
    },
    Observation {
        source: "BIN/WORLD00/AREA030.EMI",
        edited_archive: "0f9677aaa78852f3d9cf264d1194469025cc3e010b65249be230bb3812a9c05f",
        entries: &[(
            12,
            "1df424357d536b73e3bb93e3e4ee92d4b9bc81eeb2ea964e85c4797a5520fdc9",
        )],
        family: "minigame",
        mission: "forced fishing load and replay at 12, 55 and 145",
        consumer: "Fishing READY graphic",
        observed: "Word 1033 changed 187, 44 and 0 pixels as the label left the screen.",
        limits: "This opening sequence only.",
    },
    Observation {
        source: "BIN/WORLD04/AREA175.EMI",
        edited_archive: "470ee4319bcbaecde6e5035255c10ea2229044b6c77490590fe79ffdaa4db93c",
        entries: &[(
            6,
            "92b02cf444e7a00b7356b9d1cb686b4376a99e6db2c91a213775d8fe0041c2c0",
        )],
        family: "minigame",
        mission: "forced story-7 initialization, 225 frames and replay at 12, 55 and 145",
        consumer: "Three village fairies",
        observed: "Changed colors followed the three figures. The replay changed 1139, 1184 and 1114 pixels with matching cycles.",
        limits: "Controlled story state. No natural route or other village population claim.",
    },
    Observation {
        source: "BIN/BMAGIC/MAGIC120.EMI",
        edited_archive: "93cc453df720e8da862417485bdbaf6053320de9346db04bef4971004738a72f",
        entries: &[(
            7,
            "1b9e91413507f26f81b492301d039c012f137d161707298fb65bd0bd5fee4c8c",
        )],
        family: "textured-effect",
        mission: "Original at 750, 919 and 1000, edited at 2054, 2223 and 2304, then both at 50, 198 and 530",
        consumer: "Whelp breath",
        observed: "The differences were 0, 0, 11746, 16682, 5081 and 0 pixels. Replays matched within each input.",
        limits: "One cast. Cycle counts can differ across edited and original inputs.",
    },
    Observation {
        source: "BIN/PLCHAR/PL27A.EMI",
        edited_archive: "e4b70fea68af3f76a73d3d301158a81a400a4752c68479f081ef2a81055518bb",
        entries: &[(
            3,
            "55f53bbd7c5432e27513ff5a135078af4d065000ae58aaad6d7e03d69f4e1b8f",
        )],
        family: "field-character",
        mission: "opening at 2868, mine at 330, 850, 1500 and attack at 1440",
        consumer: "Field Whelp, party hint 11, root 2",
        observed: "The palette changed 443 pixels tracking the Whelp into the mine. After battle the field colors returned on 645 pixels.",
        limits: "Tested alongside the matching battle bank. Other roots and actions remain unobserved.",
    },
    Observation {
        source: "BIN/BPLCHAR/BPLD27A.EMI",
        edited_archive: "ac94a518b11c1e64ebdc196f2d5570d2833e4811bc635e2c2619d0439e3dbaf1",
        entries: &[(
            7,
            "16473fd69e27e4803ac6a254a7aa948c2f9ea90dd4fa71ca045341c2e4c8c869",
        )],
        family: "battle-character",
        mission: "battle replay at 1350 and 2300 and attack replay at 260, 750 and 1440",
        consumer: "Battle Whelp, party hint 11, root 2",
        observed: "At battle frame 2300, image 0, cell 0x41741 and forward part order placed all 662 nontransparent pixels at the observed colors and coordinates around (255,89). The edited palette changed all 662 to green. The attack checks retained 620 before field colors returned.",
        limits: "The RAM pointer at the stop had advanced to cell 0x41774. The displayed frame matches the earlier cell. The color comparison excludes STP. First encounter only. Cycle counts differ across edited and original inputs.",
    },
    Observation {
        source: "BIN/BATTLE/BATL_OVR.EMI",
        edited_archive: "a1c3894314144f07848890a5c8163d870b07c887d35910d335156f053baefebb",
        entries: &[
            (
                1,
                "ea875056c6661fd56dbaf582675b8841b7d8c45d6b50834f7ba3243934a9c590",
            ),
            (
                2,
                "7d54eb55921fa01687e5cbc0e3b7c9bb443ced5872613790036f64f693c29b0c",
            ),
        ],
        family: "system-screen",
        mission: "target 0x801d6c2c, forced loss and two 360-frame runs",
        consumer: "Game-over sprite and CLUT",
        observed: "Both original and edited texture and palette entries matched VRAM. The edited lettering changed 134 pixels at (78..239,52..59).",
        limits: "Disposable battle state with result byte 2. No natural loss claim.",
    },
    Observation {
        source: "BIN/WORLD00/AREA004.EMI",
        edited_archive: "2f951904bb3234974e483e7465ef0c7fdfa234384caaa821312528db2520ff83",
        entries: &[
            (
                12,
                "6c5e5d691927669a30487946465565525e21ba785ae5f521a0b7d5e0ba1c062c",
            ),
            (
                14,
                "a381b80232e907a2806581c9bf47e3d6fbea73c3baa9ec0f41abb9e2dea75c72",
            ),
        ],
        family: "system-screen",
        mission: "No buttons for 1430 plus 3363 frames, replay at 75, 285 and 618",
        consumer: "GAME selector 10, SCENA16 mine, page 0x9d at (192,4), CLUT 0x7b80",
        observed: "All 4182 opaque source pixels matched. The green palette and 48 new texels changed 4230 pixels at every checkpoint with identical cycle counts.",
        limits: "First AREA004 shot only. Other locations and later fades remain unobserved.",
    },
    Observation {
        source: "BIN/WORLD00/AREA001.EMI",
        edited_archive: "f5aa45b18dd03afba1b21510b96f3cc21aff1c4659f60adeba7965e560183a04",
        entries: &[(
            13,
            "04b4b80f648b2dbc6ed82a525d45bfec14375386d417f43e441f53b20e24b055",
        )],
        family: "object-decoration",
        mission: "Forced map 1 at (35,20) and (26,24), 345 frames each",
        consumer: "Object mesh palette selectors, map entry 13",
        observed: "The first view matched. At the second location 600 pixels changed over x=14..80, y=0..13.",
        limits: "One visible placement region. No story reachability claim.",
    },
    Observation {
        source: "BIN/WORLD01/AREA049.EMI",
        edited_archive: "5d73dc9ec1be1f7e72b2b520ffdb786bf139b8c1bbbd16952effc22f7f2bd58e",
        entries: &[
            (
                7,
                "c630cb56332fedfaafad392e676a6fbda465f5ea16cfd1003828a0bea3e20da1",
            ),
            (
                8,
                "cafcd6fd62f8b4e738dcbfd61f8804be6971fbc579b51c452ae2c011c97d86ab",
            ),
        ],
        family: "textured-effect",
        mission: "Forced area 49 at (18,49), story 9, flag 6, 225 frames, repeat at 12, 55 and 145",
        consumer: "Greenhouse overlay 0x80117fac, retail page 0x3b, CLUT 0x78c5",
        observed: "The first view changed 13807 pixels. The moving glass overlay changed 13889, 13945 and 13807 pixels with equal replay cycles.",
        limits: "Disposable state. The texture and palette changed together. Other callbacks were not isolated.",
    },
    Observation {
        source: "BIN/SCENARIO/SCENA17.EMI",
        edited_archive: "556688e5c78a115e66d88a4fe79d298e5cbe80061b1c555f4a17432052afbaaa",
        entries: &[
            (
                1,
                "663a65182450c23797bab316bdee7c125d24b7d6876d6d0d641eb06ecf59c9f1",
            ),
            (
                3,
                "638df4a0679cf558b5a8dfd0e71d39ecfc3b75d4d63b7922b7de60bc1e08cf60",
            ),
        ],
        family: "system-screen",
        mission: "AREA199, scenario 17, 242 frames after 0x801f8fac",
        consumer: "Ending Fin sprite, page 0xbd and CLUT 0x7b40",
        observed: "The edited texture and palette changed 736 pixels at x=228..285, y=192..217.",
        limits: "Forced scenario on a disposable state. The shot does not establish how the player reached it.",
    },
    Observation {
        source: "BIN/SCENARIO/SCENA17.EMI",
        edited_archive: "556688e5c78a115e66d88a4fe79d298e5cbe80061b1c555f4a17432052afbaaa",
        entries: &[
            (
                2,
                "d97bf9f1e274ba18832dd571cb21fb34ecae57180e993d97ede9c3dc99b0e994",
            ),
            (
                4,
                "c649f91f98276a898d3be85719f0dbec9f9d039fa4310250cb59af37752594d0",
            ),
        ],
        family: "font",
        mission: "AREA199, scenario 17, 253 frames after 0x801f91f0, replay at 92, 337 and 628",
        consumer: "Scrolling credit glyphs on page 0x3f",
        observed: "The edited texture and palette changed 517, 517 and 491 pixels with equal replay cycles.",
        limits: "Forced scenario. Only sampled lines and their active colors were compared.",
    },
    Observation {
        source: "BIN/ETC/COMMU02.EMI",
        edited_archive: "ab64ffbeb2a6c5825382ca812a50146fee844db5869a71e2de64bb7f3c84b0e5",
        entries: &[
            (
                0,
                "b9ede3369279983d350c7c1b93b0167ea7d3b89c80524c68e2440f589d4b31ec",
            ),
            (
                1,
                "bfb54a0329239c76543717bac3e922cd4fdc6cf53aaf0f4357cd8a94ace92a5d",
            ),
            (
                4,
                "f4f267cc4d4545dc4408f344dbf4222458ae07d2f25ce685f6b0788f00891211",
            ),
        ],
        family: "minigame",
        mission: "AREA175, facility 0x17, mode 0, replay a 10z bet from 100z at frames 55, 185 and 344",
        consumer: "Casino Cash and Pot panels on page 0x1d and cards on page 0x1e",
        observed: "The panel palette changed 4684 pixels. After the deal 16069 pixels changed including one face and eight backs. Replay cycles matched.",
        limits: "Disposable state with injected facility, cash and stake. Covers the slot 602 table only.",
    },
    Observation {
        source: "BIN/ETC/START.EMI",
        edited_archive: "46f29b757edad63d8843c2ca682bc8f6e69435603881f42f350ad298e13a85a7",
        entries: &[
            (
                5,
                "aef8e7ac5415c395410e27770f333c1acdbfd06ac6fc328faa00cde342389e53",
            ),
            (
                6,
                "16669112cead6caa5db4b95bd51a172c159bfed39f0e49df6ff4022a5cc23b35",
            ),
        ],
        family: "interface",
        mission: "Opening replay, frames 402, 550 and 848 after a 1430-frame boot",
        consumer: "New Game label, page 0x2e and CLUT 0x78c2",
        observed: "Matching earlier screens. The edited index patch and palette changed 784 pixels at x=97..223, y=96..110.",
        limits: "Empty card. Load Game was not visible.",
    },
    Observation {
        source: "BIN/ETC/START.EMI",
        edited_archive: "46f29b757edad63d8843c2ca682bc8f6e69435603881f42f350ad298e13a85a7",
        entries: &[(
            7,
            "0704aaa741c6782ddaf50eebeb1524f916082342aaba0e8c6222adf3c1224404",
        )],
        family: "interface",
        mission: "Naming replay, frames 480, 520 and 637 after the menu checkpoint",
        consumer: "Animated naming figure, root 0 of the START sprite bank",
        observed: "The green palette changed 366, 482 and 434 pixels on the rotating figure. The later mine entry screen matched.",
        limits: "One actor and selected directions. Timings follow the unedited program.",
    },
    Observation {
        source: "BIN/BOSS/BOSS001.EMI",
        edited_archive: "9cecb287895c319d8bff260de903b562efc6eed373eeb7982631ea247d121138",
        entries: &[
            (
                2,
                "536ad54dab810ed098ad27f1bf3d4fa6aab553a696845b0e4de9aba940729dbc",
            ),
            (
                3,
                "d55075b23d2232085ba256f4d9ce1e371cce74f363b1202fee784d4a53b6173f",
            ),
        ],
        family: "textured-effect",
        mission: "46 frames to 0x801e6758, frame checks at 3, 5, 7 and 9, replay at 5, 17 and 36",
        consumer: "First mine hit, group 0 program 0, 4-bit page 0x1d, CLUT 0x7ec0",
        observed: "Changing duration 1 to 3 held cell offset 14 through frame 5. At 3, 5, 7 and 9 the original offsets were 20, 41, 67 and 88, the edited offsets 14, 14, 20 and 41. The green burst changed 51 and 587 pixels, then matched at frame 36.",
        limits: "The common sheet and palette changed together. The observations qualify this strike, without distinguishing identical resident sheet copies.",
    },
    Observation {
        source: "BIN/WORLD00/AREA003.EMI",
        edited_archive: "cfd123a03b5d50eac5c93f80ac2f5659fdbda84da10d63e6169597ff826a15de",
        entries: &[(
            6,
            "3462a731323bd995da64c88f2a2bb26a4717f6a39748f5b97744888ab5416e77",
        )],
        family: "enemy",
        mission: "AREA003, encounter template 3 at (54,35), 520 frames, two replays at 16, 65 and 160",
        consumer: "Eye Goo at 0x801eb630, group 5 program 1, 8-bit page 0x0b, V base 144, CLUT selector 0x85",
        observed: "Recoloring indices 161 through 191 to 0x7c1f produced 430, 440 and 440 magenta pixels at matching cycles. A second encounter position changed 604 pixels.",
        limits: "A forced encounter selects this actor. The companion program 0 duration edit was inactive.",
    },
    Observation {
        source: "BIN/WORLD00/AREA003.EMI",
        edited_archive: "d5039c6793e2b0c18fee4e8d1c439a757a7a38967d91c33bfdf079486cc7895f",
        entries: &[(
            4,
            "7b2c099163468ee3ed578829b990953563e4626b741041bbb48f21b2c5e55669",
        )],
        family: "enemy",
        mission: "AREA003, template 3, 520 frames and two replays at 16, 65 and 160",
        consumer: "Eye Goo, resident group 5 program 1, first step",
        observed: "Changing duration 2 to 8 changed the actor timer and 422 pixels on arrival. The replays differed by 382, 413 and 0 pixels.",
        limits: "Replay cycles varied by up to five across edits. This exercises a forced encounter and a single idle program.",
    },
    Observation {
        source: "BIN/BATTLE/BATTLE.EMI",
        edited_archive: "1c0ca2e482be87a2f230d64fdb2c3262e4dee5b340c6556e9b127e151f47a9f2",
        entries: &[(
            10,
            "9520188138565e27ecf1f7cbcd7419c6153fe943fba0455e9d64267b5a0f8968",
        )],
        family: "textured-effect",
        mission: "AREA003 status halfword at 0x801eb6b2 set to 0x58, 28 frames, two replays at 16, 72 and 182",
        consumer: "Status actor 0x801ec498, group 1 program 5, page 5, V base 240, CLUT 0x7bcf at 0x800357e0",
        observed: "The edited status colors produced 76 red pixels above the enemy and 118, 76 and 111 in the same region on replay at matching cycles.",
        limits: "Both battle archives were replaced. The region excludes the changed enemy. Other status programs and archive selection remain conditional.",
    },
    Observation {
        source: "BIN/BATTLE/BATL_DRA.EMI",
        edited_archive: "0511cc27db2bdb9c2a2234a85f3d33961ab21f9d6adda5ae7c1071e23477b571",
        entries: &[
            (
                0,
                "bb105356649e7f2186c7a8a17907081f127ce509a6df6d3f0a6ebbf18c235688",
            ),
            (
                1,
                "69ccd5a1d9658d7a557a382d0c8bc9085443588086e01c9545b9d2216ab55501",
            ),
        ],
        family: "interface",
        mission: "Dragon gene menu forced at 0x801462e1, 245 frames and 18 more, then a separate learned mask 0x0003ffff and Flame selection at 153, 186 and 317",
        consumer: "Gene grid, group 2, 8-bit page 0x1e, CLUT 0x7ec0, active and inactive confirmation symbols",
        observed: "The two symbols showed 368 and 356 magenta pixels. The populated menu changed 4725 pixels. Two selection replays changed 4736, 4690 and 0 menu pixels at matching cycles.",
        limits: "Controlled dispatch and learned mask. The region excludes the enemy. The 4-bit remapped icons at entries 2 and 3 were not established.",
    },
    Observation {
        source: "BIN/BATTLE/BATTLE.EMI",
        edited_archive: "7bda764f28182f4b27c8d08209505c15ddf99307982eb42fc0c392628540ccaf",
        entries: &[(
            5,
            "e45c82228f15ed99fcf8ff412e07b08e600df9b81a42919d78609bc9f70c18a3",
        )],
        family: "interface",
        mission: "Forced gene menu after 245 frames, 0x801462e6 set to 0xff and 18 further frames",
        consumer: "Group 2 selectors 18 and 19, actor 0x801ec948, first-frame cell offsets 3672 and 3686",
        observed: "Changing each X from -11 to -4 moved both 20 by 20 regions exactly seven pixels right. The enclosing regions differed by 415 and 429 pixels.",
        limits: "Both BATTLE and BATTLE2 changed. The consumer fetches the initial frame only. There is no evidence for later tokens or for a natural unlock.",
    },
    Observation {
        source: "BIN/BATTLE/BATL_DRA.EMI",
        edited_archive: "0511cc27db2bdb9c2a2234a85f3d33961ab21f9d6adda5ae7c1071e23477b571",
        entries: &[
            (
                2,
                "d3b0d90172064399597e56bd7f2b0ce45ee8aa4de11181d87326bd8b93c8c60d",
            ),
            (
                3,
                "bb2f6d6e1e63c4259f4cf7bca9c49ae791836da0c44ce7730ffe60a2c90884de",
            ),
        ],
        family: "dragon",
        mission: "Gene menu, controlled rows at 0x80145500 and 0x80145518. Left or Right, then Cross, two replays each at 20, 65 and 130 frames",
        consumer: "Data and Best lists in BATTLE entry 15 at 0x800b11dc and 0x800b1908, 4-bit page 0x3d, CLUT row 506",
        observed: "Selectors 0, 2, 6 and 1, 3, 5 remapped to 2, 7, 0 and 5, 8, 10. Each of six original icons matched all 798 visible texels. Each list changed 2394 icon pixels to 0x03ff on entry and at rest, with matching cycles.",
        limits: "Both sheets and both palette rows changed. Counts exclude the adjacent stone symbols. This covers six list selectors and no battle-form transformation.",
    },
    Observation {
        source: "BIN/BPLCHAR/PAPYD02.EMI",
        edited_archive: "28ac6b1d8c19c66187e08abe37c3dc74530e3e6736bea8820d467cc8602891dd",
        entries: &[(
            3,
            "6cec22dea0facdbb49fe9c4608cb1a3ad1f47dcd2ff2366282bf3251525a78b2",
        )],
        family: "dragon",
        mission: "Controlled AREA003 encounter after a gene-menu replay, command 151 and Ryu root 1. After palette staging, 45 frames and two replays at 39, 95 and 179 more frames.",
        consumer: "MAGIC151 form 0, hint 11, slot 564 at 0x8005f80c. Actor facing 1, selector 5, palette offset 8932.",
        observed: "All 11796 entry bytes and the 32 staged words matched each input. Moving the actor to (54,44) exposed 660, 660 and 661 changed cyan pixels in x=63..91, y=112..145 at anchor (76,140). Cycle counts matched.",
        limits: "Both replacement banks changed on this disc. The casting root, palette zero and position were forced. This does not verify gene combinations, natural availability, other facings or other forms.",
    },
    Observation {
        source: "BIN/BPLCHAR/DRG00_02.EMI",
        edited_archive: "639fc71ea2c419d3962db0f997b67d528dbd7ae002dbd61ab6ae2947f98cc2ef",
        entries: &[(
            3,
            "71eafdc07cd6f74d72e8e7102e5939c6cd4ec71ad4d15a40105d41dfb086ece0",
        )],
        family: "dragon",
        mission: "Controlled AREA003 encounter after a gene-menu replay, command 151 and Ryu root 1. After palette staging, 45 frames and two replays at 39, 95 and 179 more frames.",
        consumer: "MAGIC151 form 1, hint 11, slot 527 at 0x8005f80c. Actor facing 1, selector 5, palette offset 20556.",
        observed: "All 44404 entry bytes and the 32 staged words matched each input. The effect overlapped the figure at (159,100). After moving to (57,43), the animation changed 3213, 3213 and 3097 pixels to yellow in x=101..190, y=106..178 at equal cycles.",
        limits: "Form 1 was also forced just before the load. Both replacement banks changed on this disc. The casting root, palette zero and position were forced. This does not verify gene combinations, natural availability, other facings or other forms.",
    },
    Observation {
        source: "BIN/BPLCHAR/RTD01.EMI",
        edited_archive: "164f419db6c71aa655277f17838a136e6e33218ea022200768601c0d99839ed8",
        entries: &[(
            3,
            "b7f850b4d503570d7acc4f834265d66f322f3918e4984ff87c831789dda02fde",
        )],
        family: "battle-character",
        mission: "Controlled AREA003 encounter, command 64 on root 1. After 118 frames advance the FX controller to phase 8. Two replays at 4, 19 and 46 frames from palette staging. With the saved camera restored to (55,41), 139 frames then 39, 95 and 179 more.",
        consumer: "MAGIC064, slot 577 at 0x8005f80c. Facing and selector 1, palette zero at offset 37992, anchor (159,162).",
        observed: "All 110592 loaded bytes and 32 staged words matched each input. The first image was garbled on both runs. Then 2054 and 2421 pixels became green. With the camera held, 2421, 2452 and 2439 changed pixels followed the animation at equal cycles.",
        limits: "Both RTD01 and DRG04_00 changed on this disc. The Whelp encounter used Ryu's root, a forced position and a skipped casting phase. The evidence covers Rei's replacement draw only. It does not establish normal casting, eligibility or other slots.",
    },
    Observation {
        source: "BIN/BPLCHAR/DRG04_00.EMI",
        edited_archive: "3386b819921c8bf75a3cd81f8594dd6d38023bf702063fbead4e587f15aae869",
        entries: &[(
            3,
            "fe96dee692bbc1f19b869c00c23b50721ca1a6117f69b5809a527144fe44a6ba",
        )],
        family: "dragon",
        mission: "Controlled AREA003 encounter, command 151 on Ryu root 1. Set form 11 again at 0x801eecc4. After palette staging, 181 frames then two replays at 39, 95 and 179 more frames.",
        consumer: "MAGIC151 first-word selection, slot 545 at 0x8003b80c. Facing 1, selector 5, palette zero at offset 290976.",
        observed: "All 313320 loaded bytes and 32 staged words matched each input. The cropped draw at (236,58) changed 5220 pixels. Repositioning to (57,43) exposed 7191, 7022 and 6974 changed pixels at equal cycles. Of these, 7191, 7022 and 6399 became magenta.",
        limits: "Both RTD01 and DRG04_00 changed on this disc. The command, casting root, palette byte, form and position were forced. Other final-frame changes, natural eligibility and the other forms remain unverified.",
    },
];

#[derive(Serialize)]
pub struct ObservedResource {
    pub archive_sha256: String,
    pub consumer: &'static str,
    pub edited_archive_sha256: &'static str,
    pub edited_sha256: &'static str,
    pub family: &'static str,
    pub mission: &'static str,
    pub observation: &'static str,
    pub resource: String,
    pub scope: &'static str,
    pub sha256: String,
}

pub(crate) fn observations(index: &Index) -> Vec<ObservedResource> {
    let mut result = Vec::new();
    for case in OBSERVATIONS {
        let Some(file) = index.files.iter().find(|file| file.path == case.source) else {
            continue;
        };
        for &(slot, edited) in case.entries {
            let Some(resource) = index
                .resources
                .iter()
                .find(|r| r.source == case.source && r.entry == Some(slot))
            else {
                continue;
            };
            result.push(ObservedResource {
                archive_sha256: file.sha256.clone(),
                consumer: case.consumer,
                edited_archive_sha256: case.edited_archive,
                edited_sha256: edited,
                family: case.family,
                mission: case.mission,
                observation: case.observed,
                resource: resource.id.clone(),
                scope: case.limits,
                sha256: resource.sha256.clone(),
            });
        }
    }
    result
}
