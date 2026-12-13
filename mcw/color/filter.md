# Bedrock Edition
Okay, so I have an idea for filtering the recipes for BE to make the database smaller. This will probably also work for JE too.

The idea is we could remove all of the leaf nodes, which are colors that are not needed to craft other colors. So let's say color A is not required as an intermediate step in any other color's recipe. To test for this:
* We combine color A with all 16 dyes. Then for each result color B...
* If B was removed from filtering before (when it was an A), treat it like a color that was not removed, since we will need to find a new recipe for B in order to also remove A.
* If B does not use A on its last recipe step, then we can safely skip it.
* We then look at all 16 to 128 colors, C, that could make B. We exclude C that don't work bc of the combination of rounding and a bounds check, which took me a good bit of thinking to figure out. We also exclude C that are not obtainable to begin with XD. Almost forgot that part. Also, if you're removing multiple steps, you need to make sure to only use C with 1 less step removed than the total number of steps you're removing, which makes multistep removal a bit more complex.
* Then we check these 3 conditions: C must not be A. A must not be used in the full recipe to make C. B must not be used in the full recipe to make C.
* There must be 1 C, for every B, where the 3 conditions pass. Then we can remove A. We must then make every B use the C with the least crafting steps needed.

Now, I can just do that for all colors repeatedly until no more can be removed from the database. Then for any color, we just need to check if it can be make from another color with 1 dye added, then add that to the recipe. Oh but wait, we could just add that to our removal check and remove a 2nd dye adding step. This means for a given color, there might be up to 1024 ways we'd have to check adding 2 dyes to it. If we remove a 3rd dye adding step, then we have to check 32768 ways.

So it's just a bit of brute force the client side JavaScript.

The same approach can be used for JE.

# Java Edition
So for JE, it is far more complex. Basically, let's say we have a given output color A. Now we'll look at the 800 thousand mixers. Let's call a given mixer B. We want to find all colors C, where C combined with the mixer B, makes the color A. We can then use that in the pruning algorithm used for BE.

So a mixer is defined by its totals (TR,TG,TB,and TM). Actually I should clarify, that we're dividing TR, TG, and TB by n (the number of colors in the mixer) ahead of time for all of this. It's more convenient that way. There is also the multiplier, which is determnied by the mixer when mixed with C.
* C has color values (CR, CG, CB)
* CM = max(CR, CG, CB)
* alpha (the brightness multiplier) = (TM + CM) / max(TR + CR, TG + CG, TB + CB)
* Now, we can find the minimum and maximum for alpha. Figure out which channel of TR, TG, and TB is the largest, and which is the smallest. We'll call it CX, and we'll call the corresponding channel in C, CX. Similarly, for the minimum channle we have TN and CN.
* alpha_min comes from CX = 255, and the other channels = 0 (other chanels can actually other values, depending on the exact values of TR, TG, and TB; and the alpha value will still be the minimum).
* alpha_min = (TM + CX) / (TX + CX)
* alpha_max comes from CN = TX - TN, and the other channels = 0 (other chanels can actually other values, depending on the exact values of TR, TG, and TB; and the alpha value will still be the minimum).
* alpha_max = (TM + CN) / TX
* We should also add some wiggle room around the min and max because of floating point rounding. I'll do 2**-16 because that will definitely not miss anything.
* Now, we can cast a ray form T = (TR, TG, RB) to A. I should note T is not the base color of the mixer. The more colors the mixer has (n), the farther we'll have to go past A. However, just using an equation is simpler. A = (T*n + C)*alpha. Specifically, we want to check a range of alpha values, from A = (T*n + C)/(n+1)*alpha_min to A = (T*n + C)*alpha_max. We want to solve for C.
* C_max = (A/alpha_min*(n+1) - T)/n.
* C_min = (A/alpha_max*(n+1) - T)/n.
* Now, we have to actully draw a line sement from 1 C to the other. Then we have to build a kind of 3D shape around the line. The frustrum is wider around alpha_max. The alpha value directly determines how much value in CR, CG, or CB can be lost from rounding to an int. So we'll draw a box, extending around the C value, where we add the alpha value to it, and then also round in both directions.
* Or maybe it would be simpler to just draw a box around it. So CNR = min(C_max.R, C_min.R); CNG = min(C_max.G, C_min.G); CNB = min(C_max.B, C_min.B); CXR = max(C_max.R + alpha_max, C_min.R + alpha_min); CXG = max(C_max.G + alpha_max, C_min.G + alpha_min); CXB = max(C_max.B + alpha_max, C_min.B + alpha_min). Round CNR, CNG, and CNB down. Round CXR, CXG, and CXB up. Then you just check the values within that bounding box.



