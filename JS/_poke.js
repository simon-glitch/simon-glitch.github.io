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
    if(e.key === "x" && !e.shiftKey){
        my_framer.clicking = !my_framer.clicking;
    }
    if(e.key === "X" && e.shiftKey){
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


