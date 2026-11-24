/*
Harshad numbers can be sorted by the sum of their digits (called D in this document).

For example, 102, 1002, and 10002 all have a sum of 3. If the sum of the digits is 3 or 9 specifically, then obviously 0s can be added anywhere in the number, while other sums are more complex.

We can split a given number, into a left part (A) and right (B) part. For example, 48209 can be split into:
* 4, 8209
* 48, 209
* 482, 09
* 4820, 9
If we split at the nth digit, then the original number C = A * 10^n + B. B = A mod 10^n, and A = (C-B)/10^n.

Now, we can add 0s between the digits without changing the sum. But this does change the divisibility.

Let's set D = the sum of the digits of C. So we want to find transformations of C that divide D. It doesn't even matter if C itself divides D. The number D can be partitioned into the digits of C, and then each partition can be permutated, and then 0s can be added anywhere between the digits or after the last digit.

For D = 4, here are the partitions (permutations on the right):
* 4    | 4
* 22   | 22
* 13   | 13,31
* 112  | 112,121,211
* 1111 | 1111
Now we can present each of these as simple combinations. So for the table above, we can use 3 choose 0, 3 choose 1, 3 choose 2, and 3 choose 3.
* 3 choose 0:
    * () = 4
* 3 choose 1:
    * (0) = 13
    * (1) = 22
    * (2) = 31
* 3 choose 2:
    * (0,1) = 112
    * (0,2) = 121
    * (1,2) = 211
* 3 choose 3:
    * (0,1,2) = 1111

Now the pattern is a bit vague, so I'll also write out the examples for 5:
* 4 choose 0:
    * () = 5
* 4 choose 1:
    * (0) = 14
    * (1) = 23
    * (2) = 32
    * (3) = 41
* 4 choose 2:
    * (0,1) = 113
    * (0,2) = 122
    * (0,3) = 131
    * (1,2) = 212
    * (1,3) = 221
    * (2,3) = 311
* 4 choose 3:
    * (0,1,2) = 1112
    * (0,1,3) = 1121
    * (0,2,3) = 1211
    * (1,2,3) = 2111
* 4 choose 4:
    * (0,1,2,3) = 11111

So we can use a function that iterates through combinations without repetitions to iterate through all of the partitions. The problem is this means we have to iterate through 2^(D-1) parittions. So if D was just 20, that would be a million different partitions!

Oh actually, it's less than that, because you can't have an individual digit be more than 9.

I will leave why there are 2^(D-1) partitions as an exercise to the reader, since it is very simple.

Now because we have a limit of 9 per digit, we'll just use "dynamic programming" instead. Though I should clarify that there is nothing dynamic about this programming. I just want that to be clear.

Let's go back to the A,B split. So C = A * 10^n + B. So we can see if C divides D like this:
```
a = A mod D
b = B mod D
for(i = 0; i < n; i++)
    a = (a * (10 mod D)) mod D
return ((a + b) mod D) == 0
```

Now when we insert more 0s between A and B, that just looks like increasing n. n must be at minimum floor(log10(B)) + 1.

We can heavily, HEAVILY exploit a neat feature of modular arithmetic. See, (10^n) mod D, for all n, only has a finite number of outputs, in the range from 0 to D-1. Now, if 10 is not coprime with D, then only a subset of the possible values will be available, but that isn't really relevant. If we're trying to find a lot of possible Harshad numbers for a given D, then it would make sense to cache all of the possible values. Specifically, we can raise 10 to the powers from 1 to D-1, mod D. We know 10^0 is 1. We can store that as a list and then iterate it through the cached values and do a lot less multiplications.

You could even try to avoid all multiplications too by caching the entire multuplication table for D, but this would be O(D^2) in space, which is too much for me. You might want to though if you are looking for Harshad numbers in a particular spot. Storing the multiplication table is also the simpest thing.


Well I was working on a separate idea, trying to replicate Minecraft's actual noise functions, but it was too difficult to do the actual noise functions, since Gemini can't find the code for them and I'm not familiar with the game's code. But I did decompile the game's jar, I think. But it wouldn't be easy to go through it myself and find just the math for the noise functions. Also, the math is a bit too heavy for plain JavaScript. Which is a bummer. Ideally, I could instead make my own noise functions that take less compute and are okay for an educational demo, but that is not an easy task either. So I've given up on the idea. Also, I'm not quite sure what the purpose of having a tool like the one who put on the forum anyways. But I am also not representative of the average user. So maybe it would be useful to lots of other people.


*/


