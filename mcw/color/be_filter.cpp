/*
See be_filter.md for reference.
*/

#include <iostream>
#include <fstream>
#include <string>
#include <vector>

using std::string;
using std::vector;

namespace be{
typedef unsigned int uint;
typedef unsigned char uchar;

const char* hex = "0123456789abcdef";
string to_hex(uint c){
    return string({
        hex[(c & 0xf00000) >> 20],
        hex[(c & 0x0f0000) >> 16],
        hex[(c & 0x00f000) >> 12],
        hex[(c & 0x000f00) >>  8],
        hex[(c & 0x0000f0) >>  4],
        hex[ c & 0x00000f       ],
    });
}
string hex_c(char c){
    char* cc = new char[2];
    cc[0] = hex[c];
    cc[1] = hex[16];
    string s = string(cc);
    delete cc;
    return s;
}

class Color_Recipes{
public:
    /**
     * format per char:
     * - (ordered from most significant bit to least significant bit)
     * - first  bit: whether the color exists;
     * - second bit: whether the different between r values on the last step was odd;
     * - third  bit: whether the different between g values on the last step was odd;
     * - fourth bit: whether the different between b values on the last step was odd;
     * - last four bits: the index of the last dye added;
     */
    uchar* d;
    Color_Recipes(){
        d = new uchar[1<<24]{0};
    }
    bool exists(uint idx){
        return d[idx] & 0x80;
    }
    uchar get(uint idx){
        return d[idx];
    }
    // make sure the first bit of value is 1;
    void set(uint idx, uchar value){
        d[idx] = value;
    }
};
class Color_Exists{
public:
    uchar* d;
    Color_Exists(){
        d = new uchar[(1<<24) / 8]{0};
    }
    uchar get(uint idx){
        uchar v = d[idx / 8];
        return (v & (((uchar) 1) << (idx % 8))) >> (idx % 8);
    }
    /** `value` should only be 1 bit */
    void set(uint idx, uchar value){
        d[idx / 8] &= ~(((uchar) 1) << (idx % 8));
        d[idx / 8] |= value << (idx % 8);
    }
};

uint mix(uint a, uint b){
    return (
        ((((a & 0xff0000) + (b & 0xff0000)) >> 1) & 0xff0000) |
        ((((a & 0x00ff00) + (b & 0x00ff00)) >> 1) & 0x00ff00) |
        ((((a & 0x0000ff) + (b & 0x0000ff)) >> 1) & 0x0000ff)
    );
}
uint* base_colors = new uint[16]{
    0xf0f0f0, /* #f0f0f0 white   */
    0x9d9d97, /* #9d9d97 l_gray  */
    0x474f52, /* #474f52 gray    */
    0x1d1d21, /* #1d1d21 black   */
    0x835432, /* #835432 brown   */
    0xb02e26, /* #b02e26 red     */
    0xf9801d, /* #f9801d orange  */
    0xfed83d, /* #fed83d yellow  */
    0x80c71f, /* #80c71f lime    */
    0x5e7c16, /* #5e7c16 green   */
    0x169c9c, /* #169c9c cyan    */
    0x3ab3da, /* #3ab3da l_blue  */
    0x3c44aa, /* #3c44aa blue    */
    0x8932b8, /* #8932b8 purple  */
    0xc74ebd, /* #c74ebd magenta */
    0xf38baa, /* #f38baa pink    */
};
string* base_colors_names = new string[16]{
    string("white   "), /* #f0f0f0 */
    string("l_gray  "), /* #9d9d97 */
    string("gray    "), /* #474f52 */
    string("black   "), /* #1d1d21 */
    string("brown   "), /* #835432 */
    string("red     "), /* #b02e26 */
    string("orange  "), /* #f9801d */
    string("yellow  "), /* #fed83d */
    string("lime    "), /* #80c71f */
    string("green   "), /* #5e7c16 */
    string("cyan    "), /* #169c9c */
    string("l_blue  "), /* #3ab3da */
    string("blue    "), /* #3c44aa */
    string("purple  "), /* #8932b8 */
    string("magenta "), /* #c74ebd */
    string("pink    "), /* #f38baa */
};

auto recipes = new Color_Recipes();
auto prev_added = new Color_Exists();
auto added = new Color_Exists();
// i want to use the best depth for the filtering process;
auto depths = new Color_Recipes();
// this is the number of steps that have been filtered out (of the database) for the given color; and by equivalence, the number of steps you'll need to look backward to find its recipe;
auto filter_depths = new Color_Recipes();
uint filter_c = 0;
// we're gonna keep track of changes to help indicate whether things are working or not;
uint changes_c = 0;
auto changed = new Color_Recipes();

uint ic = 0;

/* data is exists, then parity bits, then dye; */
void add(uint color, uchar data){
    if(recipes->exists(color)) return;
    added->set(color, 1);
    recipes->set(color, data);
    // if(ic >= 17){
    //     std::cout << color << std::endl;
    // }
}

bool added_any = true;
void cycle(){
    for(uint i = 0; i < 1<<24; i++){
        prev_added->set(i, 0);
    }
    for(uint i = 0; i < 1<<24; i++){
        prev_added->set(i, added->get(i));
    }
    for(uint i = 0; i < 1<<24; i++){
        added->set(i, 0);
    }
    
    for(uint i = 0; i < 1<<24; i++){
        if(prev_added->get(i)){
            for(uint j = 0; j < 16; j++){
                uint c = base_colors[j];
                add(mix(i, c), (
                    0x80 | 
                    (((((i & 0xff0000) >> 16) - ((c & 0xff0000) >> 16)) & 1) << 6) |
                    (((((i & 0x00ff00) >>  8) - ((c & 0x00ff00) >>  8)) & 1) << 5) |
                    (((((i & 0x0000ff)      ) - ((c & 0x0000ff)      )) & 1) << 4) |
                    j
                ));
            }
        }
    }
    
    uint added_c = 0;
    for(uint i = 0; i < 1<<24; i++){
        if(added->get(i)){
            added_c++;
        }
    }
    std::cout << "Added: " << added_c << std::endl;
    added_any = (added_c > 0);
}


class Recipe{
public:
    uint start_color = 0;
    // temporary way to prevent infinite loop;
    uint depth = 0;
    uint depth_lim = 255;
    // dyes, in reverse order;
    vector<uint> done_dyes;
    // dyes, in reverse order;
    vector<uint> dyes;
    // this has no inputs because it's just a wrapper for a function; which definitely looks jank;
    Recipe(){}
    void try_last(uint color, uint filter_depth_lim){
        if(depth == 0){
            return;
        }
        // std::cout << "enter try_last" << std::endl;
        // std::cout << "color = " << color << std::endl;
        uchar data = recipes->get(color);
        // std::cout << "data = " << uint(data) << std::endl;
        if(!(data & 0x80)){
            // std::cout << "color does not exist" << std::endl;
            return;
        }
        uchar filter_depth = filter_depths->get(color);
        // we need to check if we removed this item, and then copy the logic used in filter_one;
        if(filter_depth > filter_depth_lim){
            std::cout << "Oh no! Looks like we somehow removed more steps than allowed. What fun." << std::endl;
            std::cout << "According to database:" << std::endl;
            std::cout << "* Color: " << to_hex(color) << std::endl;
            uint recipe = recipes->get(color);
            std::cout << "* Recipe: " << hex_c((recipe & 0xf0) >> 4) << hex_c(recipe & 0x0f) << std::endl;
            std::cout << "* Depth: " << uint(depths->get(color)) << std::endl;
            std::cout << "* Filter depth: " << uint(filter_depths->get(color)) << std::endl;
            std::cout << "* Changes: " << uint(changed->get(color)) << std::endl;
            
            std::cout << "Recipe from c:" << std::endl;
            for(auto it = dyes.rbegin(); it != dyes.rend(); it++){
                std::cout << "  Dye: " << base_colors_names[*it] << std::endl;
                color = mix(color, base_colors[*it]);
                std::cout << "    Color: " << to_hex(color) << std::endl;
                uint recipe = recipes->get(color);
                std::cout << "    Recipe: " << hex_c((recipe & 0xf0) >> 4) << hex_c(recipe & 0x0f) << std::endl;
                std::cout << "    Depth: " << uint(depths->get(color)) << std::endl;
                std::cout << "    Filter depth: " << uint(filter_depths->get(color)) << std::endl;
                std::cout << "    Changes: " << uint(changed->get(color)) << std::endl;
            }
            std::cout << "Start color: " << to_hex(start_color) << std::endl;
            
            abort();
        }
        else if(filter_depth > 0){
            // std::cout << "finding last step w/o using the database" << std::endl;
            // you know it is getting REAL janked up when you gotta make a Recipe inside a Recipe;
            Recipe r = Recipe();
            uint best_c = 0;
            uchar best_dye = 0;
            uchar best_depth = 255;
            uchar best_filter_depth = 255;
            for(uint dye_b = 0; dye_b < 16; dye_b++){
                uint last = base_colors[dye_b];
                uint br = (color & 0xff0000) >> 16;
                uint bg = (color & 0x00ff00) >> 8;
                uint bb = (color & 0x0000ff);
                uint lr = (last  & 0xff0000) >> 16;
                uint lg = (last  & 0x00ff00) >> 8;
                uint lb = (last  & 0x0000ff);
                uint min_r = (2 * br > lr) && (2 * br - lr < 256) ? 0 : 1;
                uint max_r = (2 * br - lr + 1 < 256) ? 1 : 0;
                uint min_g = (2 * bg > lg) && (2 * bg - lg < 256) ? 0 : 1;
                uint max_g = (2 * bg - lg + 1 < 256) ? 1 : 0;
                uint min_b = (2 * bb > lb) && (2 * bb - lb < 256) ? 0 : 1;
                uint max_b = (2 * bb - lb + 1 < 256) ? 1 : 0;
                for(uint cr = 2 * br - lr + min_r; cr <= 2 * br - lr + max_r; cr++)
                for(uint cg = 2 * bg - lg + min_g; cg <= 2 * bg - lg + max_g; cg++)
                for(uint cb = 2 * bb - lb + min_b; cb <= 2 * bb - lb + max_b; cb++){
                    uint c = (cr << 16) | (cg << 8) | cb;
                    if(!recipes->exists(c)) continue;
                    r.depth = 255;
                    if(r.has_color_in_recipe(c, color)) continue;
                    uchar depth = depths->get(c);
                    uchar filter_depth = filter_depths->get(c);
                    if(
                        filter_depth < best_filter_depth ||
                        (filter_depth == best_filter_depth && depth < best_depth)
                    ){
                        best_c = c;
                        best_dye = dye_b;
                        best_depth = depth;
                        best_filter_depth = filter_depth;
                    }
                }
            }
            if(best_depth == 255){
                std::cout << "Oh no! We removed the a for this b, and for some reason now we can't find a c, which means there is an extra annoying bug in the code somewhere and you get to spend the next 5 hours finding it, Simon! Hope you enjoy suffering XD XD." << std::endl;
                abort();
            }
            uint last = base_colors[best_dye];
            if(last == color){
                done_dyes = dyes;
                done_dyes.push_back(best_dye);
                return;
            }
            
            dyes.push_back(best_dye);
            depth--;
            try_last(best_c, filter_depth_lim - 1);
            depth++;
            dyes.pop_back();
        }
        else{
            uchar dye_i = data & 0x0f;
            uint last = base_colors[dye_i];
            if(last == color){
                // std::cout << "done? dye = " << dye_i << std::endl;
                // std::cout << "cr = " << cr << std::endl;
                // std::cout << "cg = " << cg << std::endl;
                // std::cout << "cb = " << cb << std::endl;
                done_dyes = dyes;
                done_dyes.push_back(dye_i);
                return;
            }
            uint cr = (color & 0xff0000) >> 16;
            uint cg = (color & 0x00ff00) >> 8;
            uint cb = (color & 0x0000ff);
            uint lr = (last  & 0xff0000) >> 16;
            uint lg = (last  & 0x00ff00) >> 8;
            uint lb = (last  & 0x0000ff);
            
            dyes.push_back(dye_i);
            depth--;
            // std::cout << "begin business" << std::endl;
            uint r = (2 * cr - lr) + ((data & 0x40) >> 6);
            uint g = (2 * cg - lg) + ((data & 0x20) >> 5);
            uint b = (2 * cb - lb) + ((data & 0x10) >> 4);
            uint prev = (r << 16) | (g << 8) | b;
            try_last(prev, 0);
            // std::cout << "end business" << std::endl;
            depth++;
            dyes.pop_back();
        }
    }
    void search(uint color){
        start_color = color;
        done_dyes = vector<uint>();
        dyes = vector<uint>();
        depth = depth_lim;
        try_last(color, 3);
    }
    // check if color is used in the full recipe to make result; returns false if color == result;
    bool has_color_in_recipe(uint result, uint color){
        if(depth == 0){
            return false;
        }
        
        // we check this instead of checking filter_depths, for two reasons:
        // 1. result can be a color that was removed from filtering;
        // 2. we don't need to search backward since we can just use the data in recipes; unlike try_last, which does search backward; since i will have to translate it to JavaScript in the future;
        // similarly, we dont care if color was removed from filtering, since the needed data will be in recipes;
        if(!recipes->exists(result)){
            std::cout << "Dude this color does not work: " << to_hex(result) << std::endl;
            abort();
        }
        
        uchar data = recipes->get(result);
        uchar dye_i = data & 0x0f;
        uint last = base_colors[dye_i];
        uint cr = (result & 0xff0000) >> 16;
        uint cg = (result & 0x00ff00) >> 8;
        uint cb = (result & 0x0000ff);
        uint lr = (last  & 0xff0000) >> 16;
        uint lg = (last  & 0x00ff00) >> 8;
        uint lb = (last  & 0x0000ff);
        
        depth--;
        uint r = (2 * cr - lr) + ((data & 0x40) >> 6);
        uint g = (2 * cg - lg) + ((data & 0x20) >> 5);
        uint b = (2 * cb - lb) + ((data & 0x10) >> 4);
        
        if(r > 255 || g > 255 || b > 255){
            std::cout << "result = " << result << std::endl;
            std::cout << "last = " << last << std::endl;
            std::cout << "prev = (" << int(r) << "," << int(g) << "," << int(b) << ")" << std::endl;
        }
        
        uint prev = (r << 16) | (g << 8) | b;
        if(prev == color) return true;
        if(last == result){
            return false;
        }
        return has_color_in_recipe(prev, color);
    }
    // okay yeah this code is getting repetitive, but i also dont want super jank clunky code; and dry code would be jank and clunky;
    uint _find_depth(uint color, uint a_depth){
        // std::cout << "Running _find_depth(" << color << ", " << a_depth << ")" << std::endl;
        a_depth++;
        uchar data = recipes->get(color);
        uchar dye_i = data & 0x0f;
        uint last = base_colors[dye_i];
        uint cr = (color & 0xff0000) >> 16;
        uint cg = (color & 0x00ff00) >> 8;
        uint cb = (color & 0x0000ff);
        uint lr = (last  & 0xff0000) >> 16;
        uint lg = (last  & 0x00ff00) >> 8;
        uint lb = (last  & 0x0000ff);
        if(color == last){
            return a_depth;
        }
        uint r = (2 * cr - lr) + ((data & 0x40) >> 6);
        uint g = (2 * cg - lg) + ((data & 0x20) >> 5);
        uint b = (2 * cb - lb) + ((data & 0x10) >> 4);
        return _find_depth((r << 16) | (g << 8) | b, a_depth);
    }
    uint find_depth(uint color){
        return _find_depth(color, 0);
    }
};

void verify(uint c, vector<uint> dyes){
    auto it = dyes.rbegin();
    uint color = base_colors[*it];
    for(it++; it != dyes.rend(); it++){
        color = mix(color, base_colors[*it]);
    }
    if(c == color){
        std::cout << "Recipe is correct." << std::endl;
    }
    else{
        std::cout << "Recipe is incorrect." << std::endl;
        std::cout << "Got " << color << std::endl;
    }
}

void see_recipe(string msg, uint i){
    if(!recipes->exists(i)){
        std::cout << "Color not found: " << to_hex(i) << std::endl;
        return;
    }
    std::cout << msg << to_hex(i) << std::endl;
    
    Recipe find_boi = Recipe();
    find_boi.search(i);
    
    std::cout << "Recipe [";
    for(auto it = find_boi.done_dyes.begin(); it != find_boi.done_dyes.end(); it++){
        std::cout << base_colors_names[*it] << ",";
    }
    std::cout << "]" << std::endl;
    verify(i, find_boi.done_dyes);
}

vector<char> whole_file(string file_in){
    vector<char> data = vector<char>();
    
    int size = 0x10000;
    char* txt_in = new char[size];
    auto fin = std::ifstream(file_in, std::ios_base::binary);
    fin.read(txt_in, size);
    int count = fin.gcount();
    int j = 0;
    while(count > 0){
        j++;
        for(int i = 0; i < count; i++){
            data.push_back(txt_in[i]);
        }
        fin.read(txt_in, size);
        count = fin.gcount();
    }
    fin.close();
    delete[] txt_in;
    
    return data;
}
void save_be(){
    uint size = (1<<24);
    uint i = 0;
    uchar* mychars = new uchar[size];
    for(uint j = 0; j < (1<<24); j++, i++){
        // it is a bit confusing, because this isnt used in the actual filtering process (when we're only removing one step),
        // but we do get to remove the actual data on this step;
        mychars[i] = filter_depths->get(j) > 0 ? recipes->d[j] : 0x40;
    }
    
    std::cout << "Saving..." << std::endl;
    
    auto fout = std::ofstream("be_res_filtered.bin");
    fout << "Testing.";
    for(i = 0; i < size; i++){
        fout << mychars[i];
    }
    
    std::cout << "Saved." << std::endl;
}
void load_be(){
    std::cout << "Loading..." << std::endl;
    vector<char> saved = whole_file("./be_res.bin");
    
    std::cout << "Loaded." << std::endl;
    uint i = 0;
    // skip past "Testing.";
    i += 8;
    // data is SoA: recipes, then closest;
    // recipes themselves is a bitpacked AoS: exists bit, 3 parity bits, last_dye_i;
    // but we don't need to process it much;
    uint added_c = 0;
    for(uint j = 0; j < 1<<24; j++, i++){
        recipes->d[j] = uchar(saved[i]);
        if(recipes->exists(j)) added_c++;
    }
    std::cout << "Added " << added_c << " recipes." << std::endl;
}

void recipe_examples(){
    /*
    for(uint i = 0; i < 1<<24; i++){
        if(!(prev_added->get(i))) continue;
        see_recipe(string("One of the last found colors: "), i);
    }
    */
    
    // see_recipe("second to last cycle (19 dyes)", 9683164);
    // see_recipe("second to last cycle (19 dyes)", 2528946);
    // see_recipe("second to last cycle (19 dyes)", 3762873);
    // see_recipe("second to last cycle (19 dyes)", 9292674);
    // see_recipe("second to last cycle (19 dyes)", 13608744);
    
    see_recipe("Base armor color: ", 0xA06540); /* #A06540 - Base armor color */
    
    see_recipe("Default: ",                0x44aff5); /* #44aff5 - Modified Badlands Plateau, Modified Wooded Badlands Plateau, Desert Lakes, Stony Peaks, Modified Jungle Edge, Shattered Savanna Plateau, Lush Caves, Plains, Sunflower Plains, Dripstone Caves, Deep Dark, Dark Forest Hills, Tall Birch Hills, Old Growth Birch Forest, Meadow, Old Growth Spruce Taiga, Giant Spruce Taiga Hills, Legacy Frozen Ocean, Grove, Snowy Slopes, Frozen Peaks, Jagged Peaks */
    see_recipe("Badlands: ",               0x4e7f81); /* #4e7f81 - Badlands */
    see_recipe("Eroded Badlands: ",        0x497f99); /* #497f99 - Eroded Badlands */
    see_recipe("Wooded Badlands: ",        0x55809e); /* #55809e - Badlands Plateau, Wooded Badlands */
    see_recipe("Desert: ",                 0x32a598); /* #32a598 - Desert */
    see_recipe("Desert Hills: ",           0x1a7aa1); /* #1a7aa1 - Desert Hills */
    see_recipe("Savanna: ",                0x2c8b9c); /* #2c8b9c - Savanna */
    see_recipe("Savanna Plateau: ",        0x2590a8); /* #2590a8 - Savanna Plateau, Windswept Savanna */
    see_recipe("Nether: ",                 0x905957); /* #905957 - Nether Wastes, Warped Forest, Crimson Forest, Soul Sand Valley */
    see_recipe("Basalt Deltas: ",          0x3f76e4); /* #3f76e4 - Basalt Deltas */
    see_recipe("Jungle: ",                 0x14a2c5); /* #14a2c5 - Jungle, Bamboo Jungle */
    see_recipe("Jungle Hills: ",           0x1b9ed8); /* #1b9ed8 - Jungle Hills, Modified Jungle, Bamboo Jungle Hills */
    see_recipe("Sparse Jungle: ",          0x0d8ae3); /* #0d8ae3 - Sparse Jungle */
    see_recipe("Mushroom Fields: ",        0x8a8997); /* #8a8997 - Mushroom Fields */
    see_recipe("Mushroom Field Shore: ",   0x818193); /* #818193 - Mushroom Field Shore */
    see_recipe("Beach: ",                  0x157cab); /* #157cab - Beach */
    see_recipe("Sulfur Caves: ",           0x34BF89); /* #34BF89 - Sulfur Caves */
    see_recipe("Swamp: ",                  0x617b64); /* #617b64 - Swamp */
    see_recipe("Swamp Hills: ",            0x4c6156); /* #4c6156 - Swamp Hills */
    see_recipe("Mangrove Swamp: ",         0x3a7a6a); /* #3a7a6a - Mangrove Swamp */
    see_recipe("Forest: ",                 0x1e97f2); /* #1e97f2 - Forest */
    see_recipe("Flower Forest: ",          0x20a3cc); /* #20a3cc - Flower Forest */
    see_recipe("Dark Forest: ",            0x3b6cd1); /* #3b6cd1 - Dark Forest */
    see_recipe("Wooded Hills: ",           0x056bd1); /* #056bd1 - Wooded Hills */
    see_recipe("Pale Garden: ",            0x76889d); /* #76889d - Pale Garden */
    see_recipe("Birch Forest: ",           0x0677ce); /* #0677ce - Birch Forest */
    see_recipe("Birch Forest Hills: ",     0x0a74c4); /* #0a74c4 - Birch Forest Hills */
    see_recipe("Dappled Forest: ",         0x375154); /* #375154 - Dappled Forest */
    see_recipe("Ocean: ",                  0x1787D4); /* #1787D4 - Ocean, Deep Ocean */
    see_recipe("Warm Ocean: ",             0x02b0e5); /* #02b0e5 - Warm Ocean, Deep Warm Ocean */
    see_recipe("Lukewarm Ocean: ",         0x0d96db); /* #0d96db - Lukewarm Ocean, Deep Lukewarm Ocean */
    see_recipe("Cold Ocean: ",             0x2080c9); /* #2080c9 - Cold Ocean, Deep Cold Ocean */
    see_recipe("Frozen Ocean: ",           0x2570b5); /* #2570b5 - Frozen Ocean, Deep Frozen Ocean */
    see_recipe("River: ",                  0x0084ff); /* #0084ff - River */
    see_recipe("The End: ",                0x62529e); /* #62529e - The End */
    see_recipe("Cherry Grove: ",           0x5db7ef); /* #5db7ef - Cherry Grove */
    see_recipe("Old Growth Pine Taiga: ",  0x2d6d77); /* #2d6d77 - Old Growth Pine Taiga */
    see_recipe("Giant Tree Taiga Hills: ", 0x286378); /* #286378 - Giant Tree Taiga Hills */
    see_recipe("Taiga: ",                  0x287082); /* #287082 - Taiga */
    see_recipe("Taiga Hills: ",            0x236583); /* #236583 - Taiga Hills */
    see_recipe("Taiga Mountains: ",        0x1e6b82); /* #1e6b82 - Taiga Mountains */
    see_recipe("Windswept Hills: ",        0x007bf7); /* #007bf7 - Windswept Hills */
    see_recipe("Windswept Etc.: ",         0x0e63ab); /* #0e63ab - Windswept Forest, Windswept Gravelly Hills, Gravelly Mountains+ */
    see_recipe("Mountain Edge: ",          0x045cd5); /* #045cd5 - Mountain Edge */
    see_recipe("Stony Shore: ",            0x0d67bb); /* #0d67bb - Stony Shore */
    see_recipe("Snowy Beach: ",            0x1463a5); /* #1463a5 - Snowy Beach */
    see_recipe("Snowy Plains: ",           0x14559b); /* #14559b - Snowy Plains, Ice Spikes */
    see_recipe("Snowy Mountains: ",        0x1156a7); /* #1156a7 - Snowy Mountains */
    see_recipe("Frozen River: ",           0x185390); /* #185390 - Frozen River */
    see_recipe("Snowy Taiga: ",            0x205e83); /* #205e83 - Snowy Taiga, Snowy Taiga Mountains */
    see_recipe("Snowy Taiga Hills: ",      0x245b78); /* #245b78 - Snowy Taiga Hills */
    
    // see_recipe(base_colors_names[0] + string("+") + base_colors_names[1] + string(" = "), mix(base_colors[0], base_colors[1]));
    // see_recipe(base_colors_names[2] + string("+") + base_colors_names[5] + string(" = "), mix(base_colors[2], base_colors[5]));
    // see_recipe(base_colors_names[1] + string("+") + base_colors_names[7] + string(" = "), mix(base_colors[1], base_colors[7]));
    // see_recipe(base_colors_names[3] + string("+") + base_colors_names[4] + string(" = "), mix(base_colors[3], base_colors[4]));
    // see_recipe(base_colors_names[5] + string("+") + base_colors_names[8] + string(" = "), mix(base_colors[5], base_colors[8]));
    
    uint* my_decode = new uint[256]{0};
    my_decode['0'] = 0x0; my_decode['1'] = 0x1; my_decode['2'] = 0x2; my_decode['3'] = 0x3;
    my_decode['4'] = 0x4; my_decode['5'] = 0x5; my_decode['6'] = 0x6; my_decode['7'] = 0x7;
    my_decode['8'] = 0x8; my_decode['9'] = 0x9; my_decode['a'] = 0xa; my_decode['b'] = 0xb;
    my_decode['c'] = 0xc; my_decode['d'] = 0xd; my_decode['e'] = 0xe; my_decode['f'] = 0xf;
    
    return;
    
    while(true){
        std::cout << "Which color would you like to search for (hex)?" << std::endl;
        string c_hex = "";
        // cin seems to get completely stuck if you resize the terminal; which is completely outside my control;
        // I really do want to make my own terminal library; like something that doesn't get stuck if you resize the terminal;
        std::cin >> c_hex;
        if(c_hex.size() == 0) break;
        
        // fun fact: this code shouldn't be able to hit an error;
        uint your_c = 0;
        for(auto it = c_hex.begin(); it != c_hex.end(); it++){
            your_c *= 16;
            your_c += my_decode[*it];
        }
        if(!your_c) continue;
        bool e = recipes->exists(your_c);
        std::cout << "You color exists? " << (e ? "Yes." : "No.") << std::endl;
        if(!e) continue;
        
        see_recipe(string("Your color: "), your_c);
    }
}
void graph_be(){
    uint* graph = new uint[4096]{0};
    for(uint i = 0; i < 1<<24; i++){
        if(!(recipes->exists(i))) continue;
        graph[
            ((i & 0xf00000) >> 12) |
            ((i & 0x00f000) >>  8) |
            ((i & 0x0000f0) >>  4)
        ]++;
    }
    for(uint ir = 0; ir < 16; ir++){
        string a = "";
        std::cin >> a;
        
        std::cout << "ir = " << ir << ":" << std::endl;
        for(uint ig = 0; ig < 16; ig++){
            std::cout << "  |";
            for(uint ib = 0; ib < 16; ib++){
                uint i = (ir << 8) | (ig << 4) | ib;
                uint j = graph[i];
                if(j > 0x0fff)
                std::cout
                    << " "
                    << (hex_c((j & 0xf000) >> 12))
                    << (hex_c((j & 0x0f00) >>  8))
                    << (hex_c((j & 0x00f0) >>  4))
                    << (hex_c((j & 0x000f)      ));
                else if(j > 0x00ff)
                std::cout
                    << "  "
                    << (hex_c((j & 0x0f00) >>  8))
                    << (hex_c((j & 0x00f0) >>  4))
                    << (hex_c((j & 0x000f)      ));
                else if(j > 0x000f)
                std::cout
                    << "   "
                    << (hex_c((j & 0x00f0) >>  4))
                    << (hex_c((j & 0x000f)      ));
                else if(j > 0x0000)
                std::cout
                    << "    "
                    << (hex_c((j & 0x000f)      ));
                else
                std::cout
                    << "    .";
                // that was cool!
            }
            std::cout << std::endl;
        }
    }
    
    delete graph;
}

void find_all_depths(){
    Recipe r = Recipe();
    for(uint i = 0; i < 1<<24; i++){
        if(recipes->exists(i)){
            depths->set(i, r.find_depth(i));
        }
    }
}

/*
input = 2 * result - dye + 1 always works for all cases of mixing an even and an odd;

if the dye has an even number, then we check both of these:
* input = 2 * result - dye;
* input = 2 * result - dye + 1;
if the odd number is from the dye, there are still two possibilities:
* input = 2 * result - dye;
* input = 2 * result - dye + 1; why? well let's see;
    * result = (input + dye - (input is odd ? 1 : 0)) / 2;
    * input is even, so:
    * result = (input + dye) / 2;
    * result = (2 * result - dye + 1 + dye) / 2;
    * result = (2 * result + 1) / 2;
    * since the 1/2 is rounded down, it works;

okay, so we check input = 2 * result - dye + (0 and 1) for all cases; im glad i proved that it works;
*/
/**
 * checks if one color can be removed and then removes it;
 * @param max_filter_depth maximum value for filter depth of B in filter_depths; the filter depth for C is therefore required to be max_filter_depth-1 or less; max_filter_depth should be at least 1, since otherwise nothing can be filtered;
 * @param can_make_depth_worse whether the filtering process is allowed to make color recipes longer (which would increase depth);
 */
void filter_one(uint a, uchar max_filter_depth, bool can_make_depth_worse){
    if(filter_depths->get(a) >= max_filter_depth) return;
    
    bool replaced[16] = {false};
    uint replaced_bs[16] = {};
    uchar replaced_recipes[16] = {};
    uchar replaced_depths[16] = {};
    uchar replaced_filter_depths[16] = {};
    for(uint dye_a = 0; dye_a < 16; dye_a++){
        uint b = mix(a, base_colors[dye_a]);
        // if there is a b that exists, but was removed from filtering before:
        // we need to check if it has another way to make it, while meeting all of the conditions;
        // this is sort of implied, but you really have to keep it in mind; it is required for any filtering depth limit;
        Recipe r = Recipe();
        r.depth = 1;
        if(!r.has_color_in_recipe(b, a)){
            // std::cout << "skipping because b does not use a at dye_a = " << dye_a << std::endl;
            // std::cout << "RECIPE = " << uint(recipes->get(b)) << std::endl;
            continue;
        }
        replaced[dye_a] = true;
        replaced_bs[dye_a] = b;
        replaced_recipes[dye_a] = recipes->get(b);
        uchar replaced_depth = depths->get(b);
        replaced_depths[dye_a] = replaced_depth;
        replaced_filter_depths[dye_a] = filter_depths->get(b);
        uint best_c = 0;
        uchar best_dye = 0;
        uchar best_depth = 255;
        uchar best_filter_depth = 255;
        // so it's actually going to vary between 16 and 128 colors;
        // basically, we check to see if the 8 possible value per dye are on the edge of RGB cube, completely within it, or completely outside it;
        // so this literally checks edge cases and handles them with for loops;
        for(uint dye_b = 0; dye_b < 16; dye_b++){
            uint last = base_colors[dye_b];
            uint br = (b & 0xff0000) >> 16;
            uint bg = (b & 0x00ff00) >> 8;
            uint bb = (b & 0x0000ff);
            uint lr = (last  & 0xff0000) >> 16;
            uint lg = (last  & 0x00ff00) >> 8;
            uint lb = (last  & 0x0000ff);
            // the following is pretty crazy code;
            // we check for the upper bound too here, since this code is crazy;
            uint min_r = (2 * br > lr) && (2 * br - lr < 256) ? 0 : 1;
            // when 2 * br - lr == -1, this will see 0 < 256, which will pass; which is what we want, because we will then check 0 as an input;
            // when 2 * br - lr < -1, this will see huge_value < 255, and will set max_r = 0; which funny enough, will prevent us from checking negative numbers;
            uint max_r = (2 * br - lr + 1 < 256) ? 1 : 0;
            uint min_g = (2 * bg > lg) && (2 * bg - lg < 256) ? 0 : 1;
            uint max_g = (2 * bg - lg + 1 < 256) ? 1 : 0;
            uint min_b = (2 * bb > lb) && (2 * bb - lb < 256) ? 0 : 1;
            uint max_b = (2 * bb - lb + 1 < 256) ? 1 : 0;
            // when 2 * br - lr == -1, an underflow happens, and then an overflow, and then the code runs correctly;
            for(uint cr = 2 * br - lr + min_r; cr <= 2 * br - lr + max_r; cr++)
            for(uint cg = 2 * bg - lg + min_g; cg <= 2 * bg - lg + max_g; cg++)
            for(uint cb = 2 * bb - lb + min_b; cb <= 2 * bb - lb + max_b; cb++){
                uint c = (cr << 16) | (cg << 8) | cb;
                if(!recipes->exists(c)) continue;
                if(c == a) continue;
                r.depth = 255;
                if(r.has_color_in_recipe(c, a)) continue;
                r.depth = 255;
                if(r.has_color_in_recipe(c, b)) continue;
                // std::cout << "  b = " << b;
                // std::cout << "; c = " << c << std::endl;
                uchar filter_depth = filter_depths->get(c);
                // here is how we'll handle removing multiple steps! nice and clean;
                if(filter_depth >= max_filter_depth) continue;
                uchar depth = depths->get(c);
                // OPTIONAL: avoid making depth worse;
                if(!can_make_depth_worse && depth >= replaced_depth) continue;
                if(
                    filter_depth < best_filter_depth ||
                    (filter_depth == best_filter_depth && depth == best_depth)
                ){
                    best_c = c;
                    best_dye = dye_b;
                    best_depth = depth;
                    best_filter_depth = filter_depth;
                }
            }
        }
        if(best_depth != 255 && best_depth > 200){
            std::cout << "Seems the depth really does explode like I expected it to." << std::endl;
            abort();
        }
        if(best_depth > 40){
            // this undoing logic is a bit jank but it is fine;
            for(uint i = 0; i < dye_a; i++){
                if(!replaced[i]) continue;
                uint b = replaced_bs[i];
                recipes->set(b, replaced_recipes[i]);
                depths->set(b, replaced_depths[i]);
                filter_depths->set(b, replaced_filter_depths[i]);
            }
            // std::cout << "  undoing at dye_a = " << dye_a << std::endl;
            // std::cout << "  a = " << a << std::endl;
            // std::cout << "  b = " << b << std::endl;
            // std::cout << "  depth of a = " << uint(depths->get(a)) << std::endl;
            // std::cout << "  depth of b = " << uint(depths->get(b)) << std::endl;
            return;
        }
        uint last = base_colors[best_dye];
        if(mix(last, best_c) != b){
            std::cout << "The new recipe for b does not work." << std::endl;
            std::cout << "  b: " << b << std::endl;
            std::cout << "  dye: " << last << std::endl;
            std::cout << "  c: " << best_c << std::endl;
            std::cout << "  mix: " << mix(last, best_c) << std::endl;
            abort();
        }
        recipes->set(b,
            0x80 |
            (((((last & 0xff0000) >> 16) - ((best_c & 0xff0000) >> 16)) & 1) << 6) |
            (((((last & 0x00ff00) >>  8) - ((best_c & 0x00ff00) >>  8)) & 1) << 5) |
            (((((last & 0x0000ff)      ) - ((best_c & 0x0000ff)      )) & 1) << 4) |
            best_dye
        );
        depths->set(b, best_depth + 1);
        filter_depths->set(b, best_filter_depth > 0 ? best_filter_depth + 1 : 0);
    }
    // track changes;
    for(uint dye_a = 0; dye_a < 16; dye_a++){
        if(!replaced[dye_a]) continue;
        changes_c++;
        uint b = mix(a, base_colors[dye_a]);
        if(changed->get(b) == 255){
            std::cout << "Oh no! I have very bad news, Simon! " << b << " has changed recipe 256 times! Your data structure doesn't allow for values greater than 255, so the entire world is going to explode! Just kidding about the last part." << std::endl;
            abort();
        }
        changed->set(b, changed->get(b) + 1);
        
        // std::cout << "Changes on b = " << to_hex(b) << ":" << std::endl;
        // std::cout << "Exists: " << uint((replaced_recipes[dye_a] & 0x80) >> 7) << " -> " << uint(recipes->exists(b)) << std::endl;
        // std::cout << "Parity: " << uint((replaced_recipes[dye_a] & 0x70) >> 4) << " -> " << uint((recipes->get(b) & 0x70) >> 4) << std::endl;
        // std::cout << "Dye: " << uint(replaced_recipes[dye_a] & 0xf) << " -> " << uint(recipes->get(b) & 0xf) << std::endl;
        // std::cout << "Depth: " << uint(replaced_depths[dye_a]) << " -> " << uint(depths->get(b)) << std::endl;
    }
    filter_c++;
    filter_depths->set(a, filter_depths->get(a) + 1);
}
void filter_sub(uchar min_depth, uchar max_depth, uchar filter_depth_lim, bool can_make_depth_worse, uint& log_next){
    for(uint depth = max_depth; depth >= min_depth; depth--){
        bool didnt_this_depth = true;
        for(uint a = 0; a < 1 << 24; a++){
            if(recipes->exists(a) && depths->get(a) == depth){
                filter_one(a, filter_depth_lim, can_make_depth_worse);
                if(changes_c > log_next){
                    while(changes_c > log_next) log_next += 100000;
                    if(didnt_this_depth){
                        std::cout << "depth = " << depth << std::endl;
                        didnt_this_depth = false;
                    }
                    std::cout << "  A = " << a << std::endl;
                    std::cout << "  changes_c = " << changes_c << std::endl;
                }
            }
        }
    }
}
// just loops over all colors, trying filter_one until its done;
void filter(){
    /*
    0x169c9c, -- #169c9c cyan    ;
    0x1d1d21, -- #1d1d21 black   ;
    0x3ab3da, -- #3ab3da l_blue  ;
    0x3c44aa, -- #3c44aa blue    ;
    0x474f52, -- #474f52 gray    ;
    0x5e7c16, -- #5e7c16 green   ;
    0x80c71f, -- #80c71f lime    ;
    0x835432, -- #835432 brown   ;
    0x8932b8, -- #8932b8 purple  ;
    0x9d9d97, -- #9d9d97 l_gray  ;
    0xb02e26, -- #b02e26 red     ;
    0xc74ebd, -- #c74ebd magenta ;
    0xf0f0f0, -- #f0f0f0 white   ;
    0xf38baa, -- #f38baa pink    ;
    0xf9801d, -- #f9801d orange  ;
    0xfed83d, -- #fed83d yellow  ;
    */
    // so filtering each of these works, but attempting to filter everything (and ALWAYS failing) and then trying to filtering these does not work; which means that changes are being made, but somehow never recorded;
    // filter_one(0x169c9c); // cyan    ;
    // filter_one(0x1d1d21); // black   ;
    // filter_one(0x3ab3da); // l_blue  ;
    // filter_one(0x3c44aa); // blue    ;
    // filter_one(0x474f52); // gray    ;
    // filter_one(0x5e7c16); // green   ;
    // filter_one(0x80c71f); // lime    ;
    // filter_one(0x835432); // brown   ;
    // filter_one(0x8932b8); // purple  ;
    // filter_one(0x9d9d97); // l_gray  ;
    // filter_one(0xb02e26); // red     ;
    // filter_one(0xc74ebd); // magenta ;
    // filter_one(0xf0f0f0); // white   ;
    // filter_one(0xf38baa); // pink    ;
    // filter_one(0xf9801d); // orange  ;
    // filter_one(0xfed83d); // yellow  ;
    uint log_next = 0;
    uint prev_changes_c = changes_c;
    // so weird problem: doing multipler iterations of this does not allow it to remove more recipes;
    // actually maybe that makes sense;
    filter_sub(6, 40, 1, false, log_next);
    filter_sub(5, 40, 2, true, log_next);
    // okay, this second pass does not work;
    // it fails to extend anything, which doesn't make sense; it should simply be able to extend the recipes with 1 removal;
    // in fact, mathematically, this should remove at least 1; so it removing NONE means there is a bug, without a doubt;
    // okay, i have even WORSE news; this actually UNFILTERS some numbers; you know what that means?
    // filter_sub(2, true, log_next);
    // while(true){
    //     if(prev_changes_c == changes_c) break;
    //     prev_changes_c = changes_c;
    // }
}
void depth_table(){
    std::cout << "(Depth: Number of recipes with that depth):" << std::endl;
    for(uint depth = 1; depth < 255; depth++){
        uint depth_c = 0;
        for(uint i = 0; i < 1<<24; i++){
            if(depths->get(i) == depth) depth_c++;
        }
        if(depth_c == 0) break;
        std::cout << "* " << depth << ": " << depth_c << std::endl;
    }
    std::cout << "----" << std::endl;
}

int main(int argc, char const *argv[]){
    load_be();
    find_all_depths();
    // std::cout << "Depth for brown: " << uint(depths->get(0x835432)) << std::endl;
    depth_table();
    filter();
    depth_table();
    // Recipe r = Recipe();
    // r.depth = 255;
    // std::cout << "Gray in 7b3e3c? " << (r.has_color_in_recipe(0x7b3e3c, base_colors[2]) ? "Y" : "n") << std::endl;
    // r.depth = 255;
    // std::cout << "Red  in 7b3e3c? " << (r.has_color_in_recipe(0x7b3e3c, base_colors[5]) ? "Y" : "n") << std::endl;
    // std::cout << "Depth for 7b3e3c: " << uint(depths->get(0x7b3e3c)) << std::endl;
    // std::cout << "Recipe for 7b3e3c: " << uint(recipes->get(0x7b3e3c)) << std::endl;
    
    // changes_c includes duplicate changes to the same recipe; meaning it is the sum of changed;
    std::cout << "Made " << changes_c << " changes." << std::endl;
    uint changed_c = 0;
    for(uint i = 0; i < 1<<24; i++){
        if(changed->get(i) > 0) changed_c++;
    }
    std::cout << "Changed " << changed_c << " recipes." << std::endl;
    
    uint filtered_c = 0;
    uint exists_c = 0;
    for(uint i = 0; i < 1<<24; i++){
        if(filter_depths->get(i) > 0) filtered_c++;
        if(recipes->exists(i) > 0) exists_c++;
    }
    std::cout << "Filtered out " << (exists_c - filtered_c) << " recipes." << std::endl;
    
    save_be();
    recipe_examples();
    
    return 0;
}
};

int main(int argc, char const *argv[]){
    int r = be::main(argc, argv);
    return 0;
}

/*
g++ be_filter.cpp -O3 -o be_filter.exe
./be_filter.exe

Loading...
Loaded.
Added 4732109 recipes.
  A = 5912986
  changes_c = 3
  A = 12929075
  changes_c = 100002
  A = 3310507
  changes_c = 200003
  A = 4468781
  changes_c = 300002
  A = 5543882
  changes_c = 400001
  A = 6581675
  changes_c = 500001
  A = 7615782
  changes_c = 600001
  A = 8617372
  changes_c = 700001
  A = 9618627
  changes_c = 800001
  A = 10601928
  changes_c = 900001
  A = 11550304
  changes_c = 1000002
  A = 12409009
  changes_c = 1100001
  A = 13287551
  changes_c = 1200003
  A = 14191234
  changes_c = 1300001
  A = 15121528
  changes_c = 1400001
  A = 5079179
  changes_c = 1500005
  A = 6902124
  changes_c = 1600007
  A = 8291947
  changes_c = 1700007
  A = 10186613
  changes_c = 1800005
  A = 15120961
  changes_c = 1900004
Made 1900307 changes.
Changed 1405458 recipes.
Filtered out 856069 recipes.
Base armor color: a06540
Recipe [brown   ,brown   ,pink    ,yellow  ,orange  ,]
Recipe is correct.
Color not found: 44aff5
Badlands: 4e7f81
Recipe [cyan    ,brown   ,magenta ,green   ,l_blue  ,]
Recipe is correct.
Eroded Badlands: 497f99
Recipe [cyan    ,blue    ,l_gray  ,orange  ,magenta ,]
Recipe is correct.
Wooded Badlands: 55809e
Recipe [cyan    ,magenta ,blue    ,lime    ,white   ,gray    ,]
Recipe is correct.
Desert: 32a598
Recipe [cyan    ,l_blue  ,lime    ,l_blue  ,lime    ,black   ,]
Recipe is correct.
Color not found: 1a7aa1
Savanna: 2c8b9c
Recipe [cyan    ,l_blue  ,gray    ,black   ,magenta ,blue    ,]
Recipe is correct.
Savanna Plateau: 2590a8
Recipe [cyan    ,l_blue  ,blue    ,cyan    ,black   ,gray    ,blue    ,]
Recipe is correct.
Nether: 905957
Recipe [red     ,cyan    ,pink    ,orange  ,purple  ,black   ,]
Recipe is correct.
Color not found: 3f76e4
Color not found: 14a2c5
Color not found: 1b9ed8
Color not found: 0d8ae3
Mushroom Fields: 8a8997
Recipe [l_gray  ,l_blue  ,red     ,magenta ,red     ,magenta ,brown   ,]
Recipe is correct.
Mushroom Field Shore: 818193
Recipe [l_gray  ,blue    ,l_gray  ,red     ,lime    ,l_blue  ,]
Recipe is correct.
Color not found: 157cab
Color not found: 34bf89
Swamp: 617b64
Recipe [blue    ,lime    ,lime    ,red     ,lime    ,]
Recipe is correct.
Swamp Hills: 4c6156
Recipe [gray    ,green   ,blue    ,cyan    ,white   ,black   ,]
Recipe is correct.
Mangrove Swamp: 3a7a6a
Recipe [cyan    ,green   ,black   ,purple  ,pink    ,brown   ,]
Recipe is correct.
Color not found: 1e97f2
Color not found: 20a3cc
Color not found: 3b6cd1
Color not found: 056bd1
Pale Garden: 76889d
Recipe [l_gray  ,blue    ,l_blue  ,l_gray  ,brown   ,lime    ,]
Recipe is correct.
Color not found: 0677ce
Color not found: 0a74c4
Dappled Forest: 375154
Recipe [gray    ,black   ,cyan    ,cyan    ,pink    ,black   ,]
Recipe is correct.
Color not found: 1787d4
Color not found: 02b0e5
Color not found: 0d96db
Color not found: 2080c9
Color not found: 2570b5
Color not found: 0084ff
The End: 62529e
Recipe [blue    ,magenta ,black   ,l_blue  ,white   ,lime    ,]
Recipe is correct.
Color not found: 5db7ef
Old Growth Pine Taiga: 2d6d77
Recipe [cyan    ,gray    ,black   ,purple  ,gray    ,]
Recipe is correct.
Giant Tree Taiga Hills: 286378
Recipe [cyan    ,black   ,purple  ,black   ,blue    ,gray    ,cyan    ,]
Recipe is correct.
Taiga: 287082
Recipe [cyan    ,blue    ,black   ,green   ,gray    ,green   ,gray    ,]
Recipe is correct.
Color not found: 236583
Color not found: 1e6b82
Color not found: 007bf7
Color not found: 0e63ab
Color not found: 045cd5
Color not found: 0d67bb
Color not found: 1463a5
Color not found: 14559b
Color not found: 1156a7
Color not found: 185390
Color not found: 205e83
Color not found: 245b78
Saving...
Saved.


(Before filtering) (Depth: Number of recipes with that depth):
* 1: 16
* 2: 120
* 3: 1920
* 4: 30606
* 5: 449760
* 6: 2656378
* 7: 1401502
* 8: 157177
* 9: 21106
* 10: 7293
* 11: 3286
* 12: 1508
* 13: 720
* 14: 381
* 15: 183
* 16: 77
* 17: 46
* 18: 23
* 19: 5
* 20: 2
----
(After filtering) (Depth: Number of recipes with that depth):
* 1: 16
* 2: 120
* 3: 1920
* 4: 30606
* 5: 449760
* 6: 332449
* 7: 826927
* 8: 937443
* 9: 493303
* 10: 412621
* 11: 322120
* 12: 242685
* 13: 183872
* 14: 142387
* 15: 109884
* 16: 81199
* 17: 57509
* 18: 39940
* 19: 26273
* 20: 16721
* 21: 10337
* 22: 6319
* 23: 3645
* 24: 2082
* 25: 1081
* 26: 508
* 27: 219
* 28: 93
* 29: 45
* 30: 21
* 31: 4
----
Made 5912210 changes.
Changed 3882499 recipes.
Filtered out 3111325 recipes.
Saving...
Saved.

[...]

Wooded Badlands: 55809e
Oh no! Looks like we somehow removed more steps than allowed. What fun.
According to database:
* Color: 385294
* Recipe: ac
* Depth: 9
* Filter depth: 2
* Changes: 1Recipe from c:
  Dye: black   
    Color: 2a375a
    Recipe: f3
    Depth: 8
    Filter depth: 0
    Changes: 1
  Dye: blue    
    Color: 333d82
    Recipe: ac
    Depth: 9
    Filter depth: 0
    Changes: 1
  Dye: blue    
    Color: 374096
    Recipe: ec
    Depth: 10
    Filter depth: 0
    Changes: 1
  Dye: pink    
    Color: 9565a0
    Recipe: af
    Depth: 11
    Filter depth: 0
    Changes: 1
  Dye: cyan    
    Color: 55809e
    Recipe: ea
    Depth: 12
    Filter depth: 0
    Changes: 3
Start color: 5603486

Well, the recipe worked until it found a filter depth 0 color looking at uhhh well filter depth 1 or more (I didn't log the value XD) color.
*/
