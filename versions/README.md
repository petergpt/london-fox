# All 39 versions

[London Fox](../README.md) · [Build a version](../docs/build.md) · [Model guide](../docs/model.md)

Open a version to compare its shape, read the changed files and try it locally. The last column jumps straight to the C++ generator.

The five head studies use a front pose. Version 06 shows the first standing fox. From 07 onward the renders use frame 750, about 30 seconds into the take. Versions 01–11 use the latest lighting and 12–39 use their release lighting. The local viewer shares one renderer across all versions.

[01 Head studies](#head-studies) · [06 Body and movement](#body-and-movement) · [15 Light and weight](#light-and-weight) · [24 Coat and expression](#coat-and-expression) · [32 Eyes and fine detail](#eyes-and-fine-detail)

## Head studies

| Preview | Version | Look for | C++ |
| --- | --- | --- | --- |
| [<img src="../docs/gallery/01.webp" alt="01 First sculpt" width="136">](../docs/gallery/01.webp) | [01 · First sculpt](01/README.md) | [Head sections, jaw and eyes](01/src/skull.hpp) | [`fox.cpp`](01/src/fox.cpp) |
| [<img src="../docs/gallery/02.webp" alt="02 First coat" width="136">](../docs/gallery/02.webp) | [02 · First coat](02/README.md) | [The first coat and whiskers](02/src/coat.hpp) | [`fox.cpp`](02/src/fox.cpp) |
| [<img src="../docs/gallery/03.webp" alt="03 Markings" width="136">](../docs/gallery/03.webp) | [03 · Markings](03/README.md) | [Markings sampled from three angles](03/src/pigment.hpp) | [`fox.cpp`](03/src/fox.cpp) |
| [<img src="../docs/gallery/04.webp" alt="04 Expression" width="136">](../docs/gallery/04.webp) | [04 · Expression](04/README.md) | [Corneal highlights and a wider jaw opening](04/src/mouth.hpp) | [`fox.cpp`](04/src/fox.cpp) |
| [<img src="../docs/gallery/05.webp" alt="05 Likeness" width="136">](../docs/gallery/05.webp) | [05 · Likeness](05/README.md) | [Eye line, muzzle and full yawn](05/src/skull.hpp) | [`fox.cpp`](05/src/fox.cpp) |

## Body and movement

| Preview | Version | Look for | C++ |
| --- | --- | --- | --- |
| [<img src="../docs/gallery/06.webp" alt="06 First body" width="136">](../docs/gallery/06.webp) | [06 · First body](06/README.md) | [First complete standing fox](06/src/body.hpp) | [`fox.cpp`](06/src/fox.cpp) |
| [<img src="../docs/gallery/07.webp" alt="07 Motion" width="136">](../docs/gallery/07.webp) | [07 · Motion](07/README.md) | [First full movement](07/src/archive.hpp) | [`fox.cpp`](07/src/fox.cpp) |
| [<img src="../docs/gallery/08.webp" alt="08 Footwork" width="136">](../docs/gallery/08.webp) | [08 · Footwork](08/README.md) | [Planted paws, spine and tail](08/src/body.hpp) | [`fox.cpp`](08/src/fox.cpp) |
| [<img src="../docs/gallery/09.webp" alt="09 Continuous skin" width="136">](../docs/gallery/09.webp) | [09 · Continuous skin](09/README.md) | [Continuous skin across the shoulders and hips](09/src/union.hpp) | [`fox.cpp`](09/src/fox.cpp) |
| [<img src="../docs/gallery/10.webp" alt="10 Winter coat" width="136">](../docs/gallery/10.webp) | [10 · Winter coat](10/README.md) | [Silver flanks and a fuller tail](10/src/pelage.hpp) | [`fox.cpp`](10/src/fox.cpp) |
| [<img src="../docs/gallery/11.webp" alt="11 Facial motion" width="136">](../docs/gallery/11.webp) | [11 · Facial motion](11/README.md) | [Ears, eyelids, jaw and tongue](11/src/pinnae.hpp) | [`fox.cpp`](11/src/fox.cpp) |
| [<img src="../docs/gallery/12.webp" alt="12 Daylight" width="136">](../docs/gallery/12.webp) | [12 · Daylight](12/README.md) | [Nostrils, seated weight and daylight](12/src/rhinarium.hpp) | [`fox.cpp`](12/src/fox.cpp) |
| [<img src="../docs/gallery/13.webp" alt="13 In step" width="136">](../docs/gallery/13.webp) | [13 · In step](13/README.md) | [Forefeet, gaze and camera alignment](13/src/paws.hpp) | [`fox.cpp`](13/src/fox.cpp) |
| [<img src="../docs/gallery/14.webp" alt="14 Balance" width="136">](../docs/gallery/14.webp) | [14 · Balance](14/README.md) | [Chest volume and weight transfer](14/src/junction.hpp) | [`fox.cpp`](14/src/fox.cpp) |

## Light and weight

| Preview | Version | Look for | C++ |
| --- | --- | --- | --- |
| [<img src="../docs/gallery/15.webp" alt="15 Woodland" width="136">](../docs/gallery/15.webp) | [15 · Woodland](15/README.md) | [Coat colour in the woodland light](15/src/dye.hpp) | [`fox.cpp`](15/src/fox.cpp) |
| [<img src="../docs/gallery/16.webp" alt="16 Stride" width="136">](../docs/gallery/16.webp) | [16 · Stride](16/README.md) | [Weight shift through a stride](16/src/motion/slide.cpp) | [`fox.cpp`](16/src/fox.cpp) |
| [<img src="../docs/gallery/17.webp" alt="17 Continuity" width="136">](../docs/gallery/17.webp) | [17 · Continuity](17/README.md) | [Hair direction over moving muscle](17/src/brush17.hpp) | [`fox.cpp`](17/src/fox.cpp) |
| [<img src="../docs/gallery/18.webp" alt="18 Silver" width="136">](../docs/gallery/18.webp) | [18 · Silver](18/README.md) | [Silver guard hairs and changing light](18/src/imprint.hpp) | [`fox.cpp`](18/src/fox.cpp) |
| [<img src="../docs/gallery/19.webp" alt="19 Poise" width="136">](../docs/gallery/19.webp) | [19 · Poise](19/README.md) | [Lower legs and the balance of the tail](19/src/shank.hpp) | [`fox.cpp`](19/src/fox.cpp) |
| [<img src="../docs/gallery/20.webp" alt="20 Instinct" width="136">](../docs/gallery/20.webp) | [20 · Instinct](20/README.md) | [Tongue movement through the yawn](20/src/oral.hpp) | [`fox.cpp`](20/src/fox.cpp) |
| [<img src="../docs/gallery/21.webp" alt="21 Bramble" width="136">](../docs/gallery/21.webp) | [21 · Bramble](21/README.md) | [Lower lip and the curl of a lick](21/src/oral.hpp) | [`fox.cpp`](21/src/fox.cpp) |
| [<img src="../docs/gallery/22.webp" alt="22 Canopy" width="136">](../docs/gallery/22.webp) | [22 · Canopy](22/README.md) | [Light across the chest and shoulder](22/src/pigment/field.cpp) | [`fox.cpp`](22/src/fox.cpp) |
| [<img src="../docs/gallery/23.webp" alt="23 Fern" width="136">](../docs/gallery/23.webp) | [23 · Fern](23/README.md) | [Compact toes and a resting tail](23/src/digits23.hpp) | [`fox.cpp`](23/src/fox.cpp) |

## Coat and expression

| Preview | Version | Look for | C++ |
| --- | --- | --- | --- |
| [<img src="../docs/gallery/24.webp" alt="24 Quill" width="136">](../docs/gallery/24.webp) | [24 · Quill](24/README.md) | [Groups of fine hairs across the chest and flank](24/src/barbs24.hpp) | [`fox.cpp`](24/src/fox.cpp) |
| [<img src="../docs/gallery/25.webp" alt="25 Rise" width="136">](../docs/gallery/25.webp) | [25 · Rise](25/README.md) | [Folded forelegs and the first step](25/src/pinnae.hpp) | [`fox.cpp`](25/src/fox.cpp) |
| [<img src="../docs/gallery/26.webp" alt="26 Hazel" width="136">](../docs/gallery/26.webp) | [26 · Hazel](26/README.md) | [Warmer eyes and finer brow markings](26/src/imprint.hpp) | [`fox.cpp`](26/src/fox.cpp) |
| [<img src="../docs/gallery/27.webp" alt="27 Alder" width="136">](../docs/gallery/27.webp) | [27 · Alder](27/README.md) | [Rear steps and the slope of the hip](27/src/haunch27.hpp) | [`fox.cpp`](27/src/fox.cpp) |
| [<img src="../docs/gallery/28.webp" alt="28 Rowan" width="136">](../docs/gallery/28.webp) | [28 · Rowan](28/README.md) | [Shorter muzzle and a white tail tip](28/src/rostrum.hpp) | [`fox.cpp`](28/src/fox.cpp) |
| [<img src="../docs/gallery/29.webp" alt="29 Bracken" width="136">](../docs/gallery/29.webp) | [29 · Bracken](29/README.md) | [A clean nose and clearer eyes](29/src/rhinarium.hpp) | [`fox.cpp`](29/src/fox.cpp) |
| [<img src="../docs/gallery/30.webp" alt="30 Sorrel" width="136">](../docs/gallery/30.webp) | [30 · Sorrel](30/README.md) | [Fine hairs that follow the eyelids](30/src/lash30.hpp) | [`fox.cpp`](30/src/fox.cpp) |
| [<img src="../docs/gallery/31.webp" alt="31 Willow" width="136">](../docs/gallery/31.webp) | [31 · Willow](31/README.md) | [Short brow hairs and the bridge of the nose](31/src/down31.hpp) | [`fox.cpp`](31/src/fox.cpp) |

## Eyes and fine detail

| Preview | Version | Look for | C++ |
| --- | --- | --- | --- |
| [<img src="../docs/gallery/32.webp" alt="32 Clover" width="136">](../docs/gallery/32.webp) | [32 · Clover](32/README.md) | [Fur at the inner corners of the eyes](32/src/eyedown32.hpp) | [`fox.cpp`](32/src/fox.cpp) |
| [<img src="../docs/gallery/33.webp" alt="33 Fallow" width="136">](../docs/gallery/33.webp) | [33 · Fallow](33/README.md) | [Swept markings, iris detail and ear folds](33/src/stripe33.hpp) | [`fox.cpp`](33/src/fox.cpp) |
| [<img src="../docs/gallery/34.webp" alt="34 Juniper" width="136">](../docs/gallery/34.webp) | [34 · Juniper](34/README.md) | [Rounded chin and moving cheek fur](34/src/pad34.hpp) | [`fox.cpp`](34/src/fox.cpp) |
| [<img src="../docs/gallery/35.webp" alt="35 Briar" width="136">](../docs/gallery/35.webp) | [35 · Briar](35/README.md) | [Quick gaze, cream neck tufts and final lick](35/src/guard35.hpp) | [`fox.cpp`](35/src/fox.cpp) |
| [<img src="../docs/gallery/36.webp" alt="36 Maple" width="136">](../docs/gallery/36.webp) | [36 · Maple](36/README.md) | [Foreleg flexion and the tail root](36/src/socket36.hpp) | [`fox.cpp`](36/src/fox.cpp) |
| [<img src="../docs/gallery/37.webp" alt="37 Aspen" width="136">](../docs/gallery/37.webp) | [37 · Aspen](37/README.md) | [The cheek lifts with the jaw](37/src/fold37.hpp) | [`fox.cpp`](37/src/fox.cpp) |
| [<img src="../docs/gallery/38.webp" alt="38 Linden" width="136">](../docs/gallery/38.webp) | [38 · Linden](38/README.md) | [Layered irises, brow hairs and softer skin folds](38/src/silk38.hpp) | [`fox.cpp`](38/src/fox.cpp) |
| [<img src="../docs/gallery/39.webp" alt="39 Hawthorn" width="136">](../docs/gallery/39.webp) | [39 · Hawthorn](39/README.md) | [Ear rims, reflections and tapered whiskers](39/src/rim39.hpp) | [`fox.cpp`](39/src/fox.cpp) |

The numbers match the models in [the catalogue](../catalog.json). The original production log also counted three steps for observation, camera alignment and viewer work. This explains why the final model is version 39 and milestone 042.
