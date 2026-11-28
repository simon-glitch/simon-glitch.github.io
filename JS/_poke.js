const my_framer = function(){
    if(!my_framer.ready) return;
    my_framer.ready = false;
    
    my_framer.on_frame();
    
    my_framer.ready = true;
};
my_framer.mul = 1;
my_framer.mspf = 16;
my_framer.frame_id = -1;
my_framer.clicking = false;
my_framer.gym_clicking = false;
my_framer.dungeon_clicking = false;
my_framer.ready = true;
my_framer.farming = 100;
my_framer.on_frame = function(){
    if(my_framer.clicking){
        // for(let i = 0; i < my_framer.mul; i++){
        // }
        // if(GymBattle.enemyPokemon()) GymBattle.clickAttack();
        Battle.clickAttack();
    }
    else if(my_framer.gym_clicking){
        // for(let i = 0; i < my_framer.mul; i++){
        // }
        // if(GymBattle.enemyPokemon()) GymBattle.clickAttack();
        GymBattle.clickAttack();
    }
    else if(my_framer.dungeon_clicking){
        DungeonBattle.clickAttack();
    }
};
/** @param {KeyboardEvent} e */
my_framer.keydown = function(e){
    // console.log(e);
    if(e.key === "x"){
        my_framer.clicking = !my_framer.clicking;
    }
    if(e.key === "X"){
        my_framer.dungeon_clicking = !my_framer.dungeon_clicking;
    }
    if(e.key === "a"){
        my_framer.gym_clicking = !my_framer.gym_clicking;
    }
    if(e.key === "z"){
        for(let i = 0; i < 100; i++) Battle.pokemonAttack();
    }
    if(e.key === "b"){
        for(let i = 0; i < 100; i++) BattleFrontierBattle.defeatPokemon();
    }
    if(e.key === "v"){
        App.game.farming.update(my_framer.farming);
    }
}
addEventListener("keydown", function(e){
    my_framer.keydown(e);
});
my_framer.start = function(){
    if(my_framer.frame_id !== -1) return;
    my_framer.frame_id = setInterval(my_framer, my_framer.mspf);
};
my_framer.stop = function(){
    if(my_framer.frame_id === -1) return;
    setInterval(my_framer.frame_id);
    my_framer.frame_id = -1;
};

my_framer.start();

App.game.multiplier.addBonus("clickAttack", ()=>100, "CHEATS");

// App.game.underground.helpers.hired()[0]._workCycleTime[Object.getOwnPropertySymbols(App.game.underground.helpers.hired()[0]._workCycleTime)[0]].X = 0.1;
// for(const m of App.game.farming.mutations) m._mutationChance = 1;
// 1000x Wanderers!
// App.game.farming.externalAuras[AuraType.Attract] = ko.pureComputed(() => 1000);
// DungeonGuides.hired[Object.getOwnPropertySymbols(DungeonGuides.hired)[0]].interval = 50;
// Object.defineProperty(SafariPokemon, "levelModifier", {get(){return 1}, set(){}});

