#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
# SPDX-FileCopyrightText: 2026 voobrazimoe
# SPDX-License-Identifier: MIT
#
# Takes the files that the badge needs out of the CD image of the GOG release
# (game.gog, a raw image with 2352 bytes a sector) of Pinball Fantasies, Pinball
# Dreams Deluxe or Pinball Illusions. Those of Dreams go into the folders DREAMS1 and
# DREAMS2 of the output folder. Epic Pinball has no CD image: its files come
# out of GOG's installer for Linux (a .sh file; it is read, not run) or out of a
# folder with the installed game, and go into the folder EPIC. Pinball Illusions
# keeps its files packed in ILLUSION.EXE; they go into the folder ILLUSION, with
# the folders that they have in it.
#   tools/extract_game.py <folder with the game, an image, or a .sh> <output folder> [--all]
#
# --all keeps every file of those folders of the CD. The program checks each file
# that it knows and says when one is not the file of the GOG release.
import hashlib
import struct
import sys
import zipfile
from pathlib import Path

FANTASIES = {
    "TABLE1.PRG": "bf6057d58f22ac31526007ee8669fce210023ccc43f64c8659596b5cbf7daa85",
    "TABLE2.PRG": "47efd95bdaae6a410cdda3e032ffff447cb62428f06e3b6f94ec5034d1411e5c",
    "TABLE3.PRG": "413e6c70d6a22629f903eaec6c1af10366b68beaedd93a4b6df489044359e0fd",
    "TABLE4.PRG": "805953261e89b3e22360e7e9867c41f6a73dec4902700e723f919fc142670f60",
    "TABLE1.MOD": "a0877e4372abe64b70d9e361bf257ea5a84c948771f0eace3433d5f6399060b5",
    "TABLE2.MOD": "728629c54311386781271308e181ac0435f0582e90870accff0a42270d467529",
    "TABLE3.MOD": "fb7bfd1c96a462cb03999d2e6f843a20d3de69ba05fcbd384a9f1c131b9a563a",
    "TABLE4.MOD": "31ad7e671ae77c07c3d075e2f1fecd3d918fd921fa23acd9a1b0b6fc07fbbcea",
}
DREAMS1 = {
    "FLIPPERS.SPR": "cd181a5ac8f77b8e1a215a9b45d122063c8453c28b2e7b7ea94eafbc80085e3e",
    "LEVEL1.MOD": "ede1dbcd7130230d31f0d9ac348a5cd9698a882b5e51515e12472158c9f950ac",
    "LEVEL2.MOD": "1764f1fd2c07634b335f511fc7582e5369e4970a633740ab06309caba50fbc0a",
    "LEVEL3.MOD": "6096e60788c11faef7959c65546ec8e10149248cce711062d4e8e956a649e1ac",
    "LEVEL4.MOD": "cfbc351ee15ee371a0a02ac57ae14b303296315bffb158872d62594a808faadf",
    "PD.EXE": "84cc7432d5d45c381c4555abfc04827224a201d79a1b87c308c511810785f6e1",
    "TABLE2M.BBX": "54788a2058138736fd4d362a47fc5de57e6ff40b6fbc02c6d7cd16148cf441c6",
    "TABLE2M.IGN": "2bd3cc57870f9aab06c9be4e140aebf81fadcfb643117b45a6c431f6b321f255",
    "TABLE2M.NTM": "d1af671fe1089cc55ee8ecd52afe3d14d9734a0c830e7888721e2326face54d0",
    "TABLE2M.STW": "0fe9c172a3517e6ae1e42b2f40ed2e934befe349b6acb803b9b62c86c1eb31ef",
    "TBLDETHI.BBX": "661ea45f63538a0b1c65503a66bb30dccc5a6290a7c5fd59ff42314a3c1e9ff5",
    "TBLDETHI.NTM": "f6e76c385605a74f64c3ab7b556adabb9361f830fe8acfa3bef71aea5c764876",
    "TBLDETHI.STW": "75b2fbc19e3ecae466bc4d7656642a8598be1fd51ca92d51b917587c6d499913",
    "TBLDETLO.BBX": "15991bae0471607cb5d0fb91dc356b8995d97d25b4c5bd6608614594c86f5b5a",
    "TBLDETLO.IGN": "eac4fc8a5feca29a000ca8c86b0379289ffa100c80896b5b081e1d7f7c3c0160",
    "TBLDETLO.NTM": "b28cd3347ce8c3deb06de2b2be17ecc1337b55b74911a9b3d6c9ebc4d7e3e511",
    "TBLDETLO.STW": "ed4fddcbe6d1a1df5c9a5d020223debdaf662f93d5543a42faf541edc01baa2a",
}
DREAMS2 = {
    "FLIPPERS.SPR": "557c740219499ef698077546f1002ee39de852f4fc5996e95a67231b78ed5ef5",
    "LEVEL1.MOD": "bb70e2029eb00d1ac549ba44c8eafa31b34211ff32f52d07fb7ebb9acde21a6d",
    "LEVEL2.MOD": "3ee397c9f4e711fbdb70299e09ceee618fd75ec2bd7be46d62ff68b3c290a9a3",
    "LEVEL3.MOD": "0e37494e9f0a83e9a357839ded00dfb2ff02cd5fed217c0988dc5581f3cec655",
    "LEVEL4.MOD": "d40a386abe45e2505339d314d11e6e86662b5f051710ec9463becce5b0410d3b",
    "PD2.EXE": "7ed99d1efeffd9a429e161d581a492dd64314649c23068a8d8dfbec2490e3c1d",
    "TABLE2M.MNG": "23df65adccd4cb40db8552aaa9ae0b92654f94bed751f22beca72c8388cae7e6",
    "TABLE2M.SFR": "bc2009c6441a52286cb43b7192f10a1ae646a32fb0c4f0d5994671a04a2fa48b",
    "TABLE2M.STT": "5536a7fbfcfba96d33b56bba9c684f4a32f8b487ec8c3c728da5d2c86d9a78c3",
    "TABLE2M.UND": "4562ce51caa7d46631f60c6a438e08c2d4bfdd006c572226ba9e3ead1fb0513d",
    "TBLDETHI.MNG": "ce81b344c3959f2f185ccc1037c4e40e540facd24576cf1920908e7cc911a841",
    "TBLDETHI.SFR": "51c0f5e8505d401dd62f94f0380186ff14a6f1bdee960c34d7a1d15d563ea7cd",
    "TBLDETHI.STT": "e5beda0915a80e31503a1fed3162e5d442917ff3453a5cabe3b695ebdc861149",
    "TBLDETHI.UND": "7f076ed25dbc448c1699ab981d15e6e4ca231ed7ec7f23472569b12767dc222f",
    "TBLDETLO.MNG": "ead0b6fc6864206dbffa90758e6045fe32f12c954649f3e13b151b60df7d123d",
    "TBLDETLO.SFR": "359142fce2077d3f0fd829a1e1340857b74215fabb9cf81fce8c4014815eabf9",
    "TBLDETLO.STT": "86b26d3620a2ad2785b582d68efa4442d3e6b425edb277d98a342b75814c31c8",
    "TBLDETLO.UND": "d3eb4c5cf754d86dcf8a2d1a6f25c5886bd26b1e90a0254093617679b51ac30b",
}
EPIC = {
    "EP1.EXE": "74386323e39a039e2864db852a178a7f0829a33490ced83420179f331837365f",
    "SONG1.PSM": "e320c93cb015fbc7bbdd4928fdfb32bc1ebd6ff4fef14e9c0ba2613f5ccc2286",
    "SFX1.PIN": "a198385798919521319497c282e242be63a7c82b29212e47e702d4150a75feaf",
    "EP2.EXE": "e1dda05a10b5486fb5fcb3de7ea239910f8463339d152674dc6ec0c88e8fb5df",
    "SONG2.PSM": "a6de15a5fd288def6d0dfb09f71733098d3ab9122327cc28a308112c2923925b",
    "SFX2.PIN": "d2d110e52f847b496cb00b9d90258487e626e2ba21d08de2f82dad9d30164583",
    "EP3.EXE": "e361922d1b0dcab6e974bc189cf12ef35600f27213ed605c7205e9047c9a64c2",
    "SONG3.PSM": "8534267781f3892431ab0f071e5877aea4040c92fccace83496f63554e881d2b",
    "SFX3.PIN": "6ff6730be46a91218d5903685e3feef87c6addb21ff1388ed34e9d1d21fe0bb1",
    "EP4.EXE": "cc7a8a888192ce4e2251266aefbce9c769b9a79493f86c6346506569c19443e3",
    "SONG4.PSM": "895f534aa42c6a79eac0b9eb92a60e3f310a6c2c2e60cb0510f4b8d5330a8f62",
    "SFX4.PIN": "50c3ab93cd4e3af47e1d012538db04fac9e103f3be0f7b521aeec2db6b775b65",
    "EP5.EXE": "9ca3bc107f71b6680244d83efbbd48cd49f4905d028a598be26183a96224aff5",
    "SONG5.PSM": "ffd19d3e1172a267ad96710322fe229007f045260222082a444ba6582c690505",
    "SFX5.PIN": "fa0900eb986fb39c39f0f22cb0caded08bfc9bbabb89219d6e2117822b98511e",
    "EP6.EXE": "8f4293af29d1bb4d4745a228d186c937a2a7f3af199434fccd1bc9080a2307b5",
    "SONG6.PSM": "7d24144febb433eb2974cf9c48183faf344451462107f6f4de14af224b4f0db1",
    "SFX6.PIN": "8fd5b483bc021cb8f04166305c3bd24da035aaffc9e457f5004f90a56bb6314f",
    "EP7.EXE": "d369f9a34d31580b1db7083cd0d268ac47f8ef0d502a3d7675c78b962d14496a",
    "SONG7.PSM": "d667540aab3240c7859dd0f8fff7ff0feb90c0cd3f0765e41e9638d949662431",
    "SFX7.PIN": "cbfc528a248ea6d8d9b6e37cb7fca1277b95339ac329e46d094b555fd93084d9",
    "EP8.EXE": "6bf4afd450756c22d9577c496b2cb03593b2d59431e3acc473838fe104aaccf2",
    "SONG8.PSM": "143d6a11ee5a7da62d8ecb3066190d07c3f082f750042ba5cc2713f43d274618",
    "SFX8.PIN": "56f3b380cba4943cca133db8055a257570084af6c2fbd30de5d3d0680528cd46",
    "EP9.EXE": "c429a0415f4e10d90fdfb2ec33feea9513cfe26050e9ddfb87c873a2fc4c208b",
    "SONG9.PSM": "94156973feb31b81284466472159ee6be66b01319917df2c129a484f14200c40",
    "SFX9.PIN": "bc3e227f4b2bc6aeb0baf7ec4c007065a45bfc7324a3f66f69100f11ee490e20",
    "EP10.EXE": "f59471b61375d720049fbd220d09809085653becb2f04cf322ddbb1f692c9a9c",
    "SONG10.PSM": "fe534cc519ebca0d3f69f60401c2d3e16c9384eca9434193349c90020cd7df60",
    "SFX10.PIN": "acbc5a5492866d16d81eeed0aff7670de67c9b23a8fb23f4a7935fe2f782eaa0",
    "EP11.EXE": "2cf73ea34b276fea0ac867fe5ebc02e3d542f64e02efde368dd59f45ed0e374d",
    "SONG11.PSM": "b80aaa41ff6c9f0387e3019040ef650f091422305aecc2cada5a8abdea7cd09a",
    "SFX11.PIN": "04216882538f597da7a74df949f276e3f3e9ca86859c2f5bf6b5d2c93d067086",
    "EP12.EXE": "f57ef937218233e4953eaaf158bacbbea9c3441891eb3b414b019f794deec20b",
    "SONG12.PSM": "fb3b520a1e85e9479ef3edeb11f994840d1fddb08f29f3c8b8490cd343937c0b",
    "SFX12.PIN": "e3a36bdb6827065bb9d447ab2bd36419354f46323619f50dcc0c47f02a9dc573",
    "EP13.EXE": "523b476df68efde7c538c0a1454020d4ed841c129c575917ab9769e89f532dbd",
    "SONG13.PSM": "93bfcfb3106844a57015c52605186cbaa2904b1915b9279e7d24cccec95eec70",
    "SFX13.PIN": "8fd5b483bc021cb8f04166305c3bd24da035aaffc9e457f5004f90a56bb6314f",
}
# From ILLUSION.EXE, with the folders that they have in it. The badge can read that
# file too; it is six times as large.
ILLUSIONS = {
    "DATA/MISC/FLIPDAT1.M": "0ac261cd516cbb80fa560f458c291eb9ca5d29780ab5e965a0f24647cbb643ed",
    "DATA/MISC/FONT1A.M": "e7806b5a4294e975eb74792c51aa11b4b044559e8a8314e206ee9be17ddc1ddf",
    "DATA/MISC/FONT1B.M": "e8c289ac5540ba08027bb075b5bde87915c648dcf83832b3c3f6d21931e53a4c",
    "DATA/MISC/FONT2A.M": "f686855192d754bb27c279942d96372eec52cab286cbe8cf86aeed074306c814",
    "DATA/MISC/FONT2B.M": "56e410e0540affb61f6cd1f4cdc93f31c02cc2f5d0e3d3a6352b1cf7b9b4e2d2",
    "DATA/MISC/FONT3.M": "df1c80dd2b05ea3ef9854cbe793c3a1542e34572c2b812c36e6200342feda68b",
    "DATA/S001/ANGLE1": "8379bc2a15a2e986400b06e18bd19eff4fd43b9d525cc446eb8cb096f86187eb",
    "DATA/S001/ANGLE2": "5fd4fc717a1ffcd783e9b141ab949e27107c43319805b450e0baadcaab2d9161",
    "DATA/S001/ANIMS/ALLANIMS.MGL": "9750bea149689c18d5b82ff7ae86d8fe0f12258d58b417121d540f213737465f",
    "DATA/S001/HIDE1.M": "d0b607d877aec15cfdd7b5cc69121f63a0eae838c0b06b13b296443eba4334c8",
    "DATA/S001/HIDE2.M": "a571a217bef07622b0a1d7008b1182415420f8cb5c7e73d3d99d02aef25e0347",
    "DATA/S001/LINK1": "cf5bb7d371134b847efd51d85698c7e7c6969380532471385692015a7c6d6cb0",
    "DATA/S001/LINK2": "0615d26e83ab2b1ebac7f892ac773091eaa27126fb9cfa82539797956f0cbe99",
    "DATA/S001/MASK1": "180d7c72eeadbdd51d7a5ddcb188d2021b646fef6659e313eef233f1e565ddde",
    "DATA/S001/MASK2": "996d95f9f705dc6cb53459c5365343eca5129b6888cc0cdd691e383c19ec139b",
    "DATA/S001/MASKS/DROPS.MGL": "28ac7599ce89313f69edf1352f1f92bebd8d453b8405ef13dbfd58ba8d92c5a3",
    "DATA/S001/MASKS/LIGHTS.MGL": "7f493b4a3ea15179de0363a4ec5ef22b0a283822dee7136915e94cd01b65e92b",
    "DATA/S001/MASKS/MASKS.MGL": "8c09b548c2eb76fffbf39f2feef7943c92e4c77665a41485a2db701c24c9b50f",
    "DATA/S001/MUSIC.MOD": "d99d6156830e16678437fad91f13adf1f62be9b398fd1879920bd1012b3f2961",
    "DATA/S001/MUSIC2.MOD": "251ccf13f5bae9f0e0da60fb9b2b21516e037ec5e265fcfef82098f9237e9839",
    "DATA/S001/PIXELS1": "1398e3538da362c9cb56a132adb5c10674a970819f0e6bf822bc0213b3803e2d",
    "DATA/S001/PIXELS2": "6afaaa0eb259245f137257fe586dba9994d869942dd015b21d67b0bcd8d0a5c4",
    "DATA/S001/SPECIAL/VM_DATA.MGL": "82131f4eeca6e25ac2d8b9b5592cef74f3c9250acb66520c47fa932eb30006c4",
    "DATA/S001/STAGE.C": "bd782b6d3b45b89d4848a4c79bac93147f8aad52dfbb82640fdfe787e69ac8cb",
    "DATA/S001/STAGE.M": "dcf8ff15883d726017e3b1982585cde847c3b99bfdc880159fa62db67f69ced2",
    "DATA/S002/ANGLE1": "9159530f0aa0e196e119ef803025f16fca390f1c51eddbfb0c8da3f2beb93906",
    "DATA/S002/ANGLE2": "b90698cfd1b98cd9e4e82dc4c579b062e6ada90d835855abf596bac706fc8635",
    "DATA/S002/ANIMS/ALLANIMS.MGL": "b62028160c1a5846318b6d897ac755703f0c8b4ce6807af4183e3d9d8d43d6c8",
    "DATA/S002/HIDE1.M": "c1c497f568d79b57879664e18f7444cd69968068a258173ff2364fd890731e30",
    "DATA/S002/HIDE2.M": "7d4b67974e6d7055b9c15e169259ac76a8a6b297b6fa31cc529fa9afaf00a8cc",
    "DATA/S002/LINK1": "0f3bedf35d9577b00cf37f6152b709b772ecb01d7ffc4638d345e43d886eabd0",
    "DATA/S002/LINK2": "d7e5175993eee5dfe47a2b96b7a76f8dbaef9d40c1cb21fcdab50197dc8dfcae",
    "DATA/S002/MASK1": "ce82b06b430801aa7749ad567ea61f4049a61f363a3d28c96782ecd4ae3f0096",
    "DATA/S002/MASK2": "8bcea5141e8f7d94fb74f66aa51a1d222deec8fd6af7b1455a51cf6ce38f73f5",
    "DATA/S002/MASKS/DROPS.MGL": "7954e6792ddf4e07955559c4f375d10a126d72fd56d566cb470d86c78a5984ff",
    "DATA/S002/MASKS/LIGHTS.MGL": "b9a78be08125c27ed94948160d953d0d4dedd356f2f426a7f67eb853104d44b1",
    "DATA/S002/MUSIC.MOD": "05951ceb5e0bc9ffbb973256ae8dd9bae0dd9c550418e6fb04910e7b889cf9a7",
    "DATA/S002/MUSIC2.MOD": "678855bd508bc9ba6221730d6abf83c801639a950a3a5a9ec90ac6f89a936fc1",
    "DATA/S002/PIXELS1": "e6018f985549b2d1862e1faa239b539ec4c0ceee3cd752ac025bac6f1635ca6d",
    "DATA/S002/PIXELS2": "850d9452932111be843fcc64c2605b3fd9b9a769a6760bfd2f6c01e241ade444",
    "DATA/S002/SPECIAL/VM_DATA.MGL": "78b29549b611332264250b486ae6503c023715fbb94a349bc9cea652f86a6c48",
    "DATA/S002/STAGE.C": "5ffa1dc3a6a3954b1ac21bf99757e5f0c57e1b31740497fbfb59770377954812",
    "DATA/S002/STAGE.M": "e204fdd87345001c7f890e37a239203b0b232f2ce46e0cf791b6b3c3c866397a",
    "DATA/S003/ANGLE1": "26728f61c7a84348399a506fe9eb8549e2796d82201a981a457710ec68d96457",
    "DATA/S003/ANGLE2": "b034675bda8ef52ddd7edcaf3b14501630b668611db175d4dc5ed29d93facea8",
    "DATA/S003/ANIMS/ALLANIMS.MGL": "1f11ae885a7fccd6f6689eb90ce39a44d67cb27c8ef713fad238f023180281a2",
    "DATA/S003/HIDE1.M": "e2c80574df48b2c40d85c8ffb4328c520ef182166ed095eea8a9655eeed592ed",
    "DATA/S003/HIDE2.M": "c72c6651c3ee4e7a11731edf4993aaf2e5014e7f26ac3f9a92046b15f05d8326",
    "DATA/S003/LINK1": "231e1e3fd59a725d6f42e469ea38b978aafd0b5f2a0b706d7b56e963d63d3df2",
    "DATA/S003/LINK2": "72b02234d3b6ec835e1d09fc63dba307874feaaac864275e262b924454ad9778",
    "DATA/S003/MASK1": "8f09b54e0a711310b8bb880f93c8f8be824a507f08aa74e260633bf0bc703088",
    "DATA/S003/MASK2": "02fb49111d8cfb0670ee37030bf077b3621d72836d7b54787c2ccd3804f50dd7",
    "DATA/S003/MASKS/DROPS.MGL": "ba705a6ffe81c96c492af96d8e2944e81ddbcec4ecb36ebfa29b9a3122281a43",
    "DATA/S003/MASKS/LIGHTS.MGL": "ba1a61b96f188d4b0360fc36dfcb3bfa090898a16f38d91bd1f613b90ec2b68b",
    "DATA/S003/MASKS/MASKS.MGL": "d21500b1121bdf2959f48c91fb421ee89d2ded8d1f4e97d1f0a0d711b4505b7c",
    "DATA/S003/MUSIC.MOD": "21bdea07ece36096664db4968fa4c6d44abf698f2da1e3228d6b2e43130ecb12",
    "DATA/S003/MUSIC2.MOD": "5df0ab5557de7e503502c280ba04c091d8800fda213b872c1b9e98a6d2881c6f",
    "DATA/S003/PIXELS1": "184d24d954a276af225130b60886b1b2a08dfec825d1a14411e65a2c1581e1da",
    "DATA/S003/PIXELS2": "4f96907b4cb2501d3799be7ab568d4e8732706afe729c571c6b89a10ab0d7efa",
    "DATA/S003/STAGE.C": "15151f433d10454231f6dd5c1149fd03cf62a5ed098703106a15f03f2565e527",
    "DATA/S003/STAGE.M": "a7650c2d310454a9e4d51b25236892e1eae771d4d56cf8a9108cec387932f434",
    "DATA/S004/ANGLE1": "286f6e595e878b78b4564dc918a52f22952703eee643ca142d81506c13700cff",
    "DATA/S004/ANGLE2": "f6e65dcabc38bc4b1271c32d320f8047768af8d6a81a33440600f2b682b40933",
    "DATA/S004/ANIMS/ALLANIMS.MGL": "fa691b995dcdc106583819e0dcc6d1ec6fd448bc98b99ce37c036ed10d125a41",
    "DATA/S004/HIDE1.M": "e79cf326e6de72cfe08640ecf06e10a0253c6f38c6c4d4288527f606ef72d587",
    "DATA/S004/HIDE2.M": "1349172e80dbeab9de48e3f953d5f32769e7a70356e716bf52927b96965c1612",
    "DATA/S004/LINK1": "db3ca4d76937267ed8d507311e43332deefebb692075ae3e8069c3580cfaf788",
    "DATA/S004/LINK2": "a97a09a1ae3379567535c6bdb4d5c2ed5a3368f3c262521ffad96116907454a8",
    "DATA/S004/MASK1": "c7780dc4908cdf62ed647fe262cc22c73bc5e44ca85ed04ec9bae17d2a1e0c9f",
    "DATA/S004/MASK2": "e28431ff8152233093028a5df178ec1d2d923048de48b6854581297772108cbf",
    "DATA/S004/MASKS/DROPS.MGL": "c2267f65d03537e3c694066bd9854dde2f0c062aa542f15507afdf01fc64ed21",
    "DATA/S004/MASKS/LIGHTS.MGL": "49aa05191dbced8949cafc18370a99a014aeaf88124427cb7ab0a0f6d3220744",
    "DATA/S004/MASKS/MASKS.MGL": "9b61ec298028ac747fcb8316ed26506a1b0311a88688280d4cd9ce5c8a164fa9",
    "DATA/S004/MUSIC.MOD": "c55858de3a6a8fa614b3926e5d6fe40fbf6bf608c5436a876616c8a80d940f05",
    "DATA/S004/PIXELS1": "423c9fd4b2e54f153a49dbaaa81124a1aefc247c40cd7b315ce081134586e6e9",
    "DATA/S004/PIXELS2": "c9112f83246a8b2d77dd4e017bf84be84978d77c1829046780aa0d3059bc18b4",
    "DATA/S004/SPECIAL/VM_DATA.MGL": "2c16f9c181b00131e6ddd17143c4d7af82c5c54b50f910877bdc1084c2ae1b83",
    "DATA/S004/STAGE.C": "4c4492a6e2eecca79a721819fdba1cbc5aabce96c7f7cef326c9d2568f2da6c9",
    "DATA/S004/STAGE.M": "ad55c7f7543214b9b1ea2c65361f44ded5cdbba82cb99c4b2ae3eb767e3c1097",
    "ILLUSION.386": "5932e424de4f82cb7a0d55261b791c0f2d3391d1a18b4e77a104da36806667b8",
    "SOURCE/T001.BPC": "120a4e1fe17e210491f0585da80cad001385d85d1c0abd5bddacc42190d7c4d1",
    "SOURCE/T001.REL": "87f076869baf1bbbf2611db05991795aff47f4774fa55965fc4bcbd0300136eb",
    "SOURCE/T002.BPC": "5e45b09055789299f01bdc53d622c0ea679a3d101224ade8bd1156283fb7245b",
    "SOURCE/T002.REL": "b1ca9163caba5bc0f353322d6249a79963f5d60354ddb1a2af5388f36c14cc3a",
    "SOURCE/T003.BPC": "abc062463827e4150646df9df7616426e4c85d281fadfdca878c1ed40d33ae65",
    "SOURCE/T003.REL": "14803d810fcf2732d88eebf53a7fb2ec271fd335f3235743754c4f849cb9c241",
    "SOURCE/T004.BPC": "138ee8e9570fd450e55d58789915853d14cdfc4b10e398d29ecc5218e86ae85f",
    "SOURCE/T004.REL": "30ac5859a4efc6d1d131e1dd8709e853c0a7b31effceb65384e060d0b1b61b53",
}
# The file to look for, the folder to write, the files with their hashes
SETS = [("TABLE1.PRG", "", FANTASIES), ("PD.EXE", "DREAMS1", DREAMS1), ("PD2.EXE", "DREAMS2", DREAMS2)]


class Image:
    """The first data track: 2352 bytes a sector (Mode 1 or Mode 2), or 2048."""

    def __init__(self, path):
        self.data = path.read_bytes()
        for self.size, self.skip in ((2352, 24), (2352, 16), (2048, 0)):
            if self.sector(16)[1:6] == b"CD001":
                return
        raise SystemExit(f"{path}: not a CD image with files")

    def sector(self, n):
        at = n * self.size + self.skip
        return self.data[at : at + 2048]

    def read(self, first, length):
        count = (length + 2047) // 2048
        return b"".join(self.sector(first + i) for i in range(count))[:length]

    def folder(self, first, length):
        """name: (first sector, length, is a folder)"""
        raw, out, at = self.read(first, length), {}, 0
        while at < len(raw):
            size = raw[at]
            if size == 0:  # the rest of this sector is empty
                at = (at // 2048 + 1) * 2048
                continue
            where, = struct.unpack_from("<I", raw, at + 2)
            count, = struct.unpack_from("<I", raw, at + 10)
            name = raw[at + 33 : at + 33 + raw[at + 32]]
            if name not in (b"\0", b"\1"):
                out[name.decode("latin1").split(";")[0].upper()] = (where, count, bool(raw[at + 25] & 2))
            at += size
        return out

    def root(self):
        record = self.sector(16)[156:190]
        return self.folder(struct.unpack_from("<I", record, 2)[0], struct.unpack_from("<I", record, 10)[0])


def find(image, folder, name):
    if name in folder:
        return folder
    for key, (first, length, is_folder) in folder.items():
        if is_folder:
            inside = image.folder(first, length)
            found = inside if name in inside else find(image, inside, name)
            if found:
                return found
    return None


def epic_files(source):
    """name: a function that reads it, for each file of Epic Pinball there"""
    if source.is_dir():
        return {p.name.upper(): p.read_bytes for p in source.iterdir() if p.name.upper() in EPIC}
    if zipfile.is_zipfile(source):
        z = zipfile.ZipFile(source)
        return {n.split("/")[-1].upper(): (lambda n=n: z.read(n)) for n in z.namelist() if n.split("/")[-1].upper() in EPIC}
    return {}


class Illusions:
    """The archive in ILLUSION.EXE, behind the DOS extender pMAX: the number of
    files, the length of the list, then for each file its name (each byte turned
    left by 3 bits, 0 at the end), place, size and packed size. After
    tools/pmax.py of https://github.com/voobrazimoe/pinball-illusions-native
    (66ea378, MIT licence)."""

    START = 0x5C50

    def __init__(self, data):
        self.data = data
        count, _ = struct.unpack_from("<HH", self.data, self.START)
        at, self.files = self.START + 4, {}
        for _ in range(count):
            end = self.data.index(0, at)
            name = bytes((b >> 3 | b << 5) & 0xFF for b in self.data[at:end]).decode("latin1").replace("\\", "/")
            self.files[name.upper()] = struct.unpack_from("<III", self.data, end + 1)
            at = end + 13

    def read(self, name):
        place, size, packed = self.files[name]
        at = self.START + place + 4
        return self.unpack(self.data[at : at + packed], size)

    @staticmethod
    def unpack(packed, size):
        """LZW with codes below 1F3Fh. An arithmetic coder codes them, for which all
        codes of the dictionary are equally likely."""
        word, top = 0xFFFFFFFF, 0x80000000
        pieces, have, held = bytes(packed) + bytes(64), 0, 0
        code, place = int.from_bytes(pieces[:4], "big"), 4
        low, high, late = 0, word, False
        out, words, last = bytearray(), [bytes([i]) for i in range(256)], None

        def shift(n):
            nonlocal code, low, high, place, have, held
            while have < n:
                held = held << 8 | pieces[place] if place < len(pieces) else held << 8
                place += 1
                have += 8
            have -= n
            code = (code << n | held >> have) & word
            held &= (1 << have) - 1
            low = low << n & word
            high = (high << n | (1 << n) - 1) & word

        while len(out) < size:
            count = len(words) + (last is not None)
            span = high - low + 1
            symbol = ((code - low + 1) * count - 1) // span
            high = low + (symbol + 1) * span // count - 1
            low += symbol * span // count
            while True:
                same = 32 - (low ^ high).bit_length()
                if same == 0:
                    # The first bits differ. After them 1 in low and 0 in high say nothing yet.
                    n = 31 - max((~low << 1 & word).bit_length(), (high << 1 & word).bit_length(), 0) + 1
                    if n:
                        late = True
                        shift(n)
                        code, low, high = code ^ top, low ^ top, high ^ top
                    break
                if late:
                    shift(1)
                    late = False
                    continue
                shift(same)
                break
            if last is None:
                text = words[symbol]
            else:
                text = words[symbol] if symbol < len(words) else last + last[:1]
                words.append(last + text[:1])
            out += text
            last = text
            if len(words) >= 0x1F3F:
                words, last = words[:256], None
        return bytes(out[:size])


def write(path, data, digest):
    """Writes a file and says whether it is the known one."""
    same = digest in (None, hashlib.sha256(data).hexdigest())
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_bytes(data)
    print(f"{path.name:12} {len(data):8}  {'ok' if same else 'NOT the file of the GOG release'}")
    return same


def write_illusions(program, out):
    archive = Illusions(program)
    good = [write(out / name, archive.read(name), ILLUSIONS[name]) for name in ILLUSIONS if name in archive.files]
    if len(good) != len(ILLUSIONS):
        print("missing:", *(name for name in ILLUSIONS if name not in archive.files))
    raise SystemExit(0 if all(good) and len(good) == len(ILLUSIONS) else 1)


def main():
    args = [a for a in sys.argv[1:] if a != "--all"]
    if len(args) != 2:
        raise SystemExit("usage: extract_game.py <folder with the game, an image, or a .sh> <output folder> [--all]")
    source, out = Path(args[0]), Path(args[1])
    epic = epic_files(source)
    if "EP1.EXE" in epic:
        (out / "EPIC").mkdir(parents=True, exist_ok=True)
        good = [write(out / "EPIC" / name, epic[name](), EPIC[name]) for name in EPIC if name in epic]
        missing = [name for name in EPIC if name not in epic]
        if missing:
            print("missing:", *missing)
        raise SystemExit(0 if all(good) and not missing else 1)
    program = source / "ILLUSION.EXE" if source.is_dir() else source
    if program.name.upper() == "ILLUSION.EXE" and program.is_file():
        write_illusions(program.read_bytes(), out / "ILLUSION")
    if source.is_dir():
        source = source / "game.gog"
    if not source.is_file():
        raise SystemExit(f"{source}: no such file")
    image = Image(source)
    files = find(image, image.root(), "ILLUSION.EXE")
    if files is not None:
        write_illusions(image.read(*files["ILLUSION.EXE"][:2]), out / "ILLUSION")
    bad, found = 0, False
    for program, folder, needed in SETS:
        files = find(image, image.root(), program)
        if files is None:
            continue
        found = True
        (out / folder).mkdir(parents=True, exist_ok=True)
        for name in sorted(files if "--all" in sys.argv else needed):
            if name not in files:
                print(f"{name}: missing")
                bad += 1
                continue
            data = image.read(*files[name][:2])
            bad += not write(out / folder / name, data, needed.get(name))
    if not found:
        raise SystemExit(f"{source}: no pinball game in this image")
    raise SystemExit(1 if bad else 0)


if __name__ == "__main__":
    main()
