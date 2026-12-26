#pragma once
// Cell coordinates use the visible 20 x 13 grid. Later stamps cut into earlier ones.
struct Chamber { const char *name; const char *tip; };
inline constexpr const char *worldNames[]={"MOSS LANTERNS","HONEY VAULT","FROST BELLS","SKIPSTONE BAY","ECHO REEF","SUNROOT",
    "SPRING CAPS","CHIME STEPS","SKY LOOM","SWITCHBACKS","TWIN FALLS","TIDE CLOCKS","SPLIT PEAKS","MORNING STAR"};
inline constexpr Chamber rooms[]={
    {"HELLO HOLLOW","TOSS TO FREE THE PUFFS"},
    {"HOPSCOTCH","LEFT OR RIGHT CHANGES POWER"},
    {"SKYLIGHT","UP FOR A TALLER ARC"},
    {"FIRST BLOOM","PINK FLOWERS RELAY A BLAST"},
    {"TUMBLE TUFTS","THE STAR IS A BONUS"},
    {"PICNIC ARCH","THE RING REACHES THROUGH ROCK"},
    {"SUNBEAM","SHORT LOBS CAN OPEN A PATH"},
    {"WHISKER WOOD","TRY A STEEP DROP"},
    {"DANDELION","MAKE THE FLOWERS POP IN ORDER"},
    {"MOON WINDOW","REWIND TO TRY A NEW ANGLE"},
    {"DRIPSTONE","PAUSE FOR CHAIN ASSIST"},
    {"GOODNIGHT GLOW","LIGHT THE GARLAND"},
    {"NUTSHELL","DARK STONE HOLDS FIRM"},
    {"TWIN SPOUTS","FIND THE GAP ABOVE THE WALL"},
    {"TEA FOR THREE","A BLOOM REACHES THREE CELLS"},
    {"LOST POCKET","PLANT A SHOT BELOW THE LIP"},
    {"COMB AND CLAY","TRY BOTH SIDES OF THE COMB"},
    {"STICKY STEPS","GRAZE THE EDGE OF EACH STEP"},
    {"PICNIC BASKET","A HIGH TOSS FALLS INSIDE"},
    {"CANDLEWICK","LIGHT THE WICK FROM BELOW"},
    {"RING ROAD","BREAK THE SHELL FROM OUTSIDE"},
    {"THREE BRIDGES","WATCH FOR THE LOW TUNNEL"},
    {"LANTERN LIFT","CLIMB THE FLOWER LADDER"},
    {"HONEY HEART","TWO FUSES GUARD THE HEART"},
    {"ICE POP","BLUE ICE TAKES TWO HITS"},
    {"PLUM SORBET","CRACKED ICE NEEDS ONE MORE"},
    {"BELL TOWER","RELAY BLASTS CAN OVERLAP"},
    {"COLD SNAP","BOLTS FLASH ALONG A ROW"},
    {"FISH BONES","STRIKE FROM THE TAIL"},
    {"SNOWDRIFT","TUNNEL THROUGH THE LOWER BANK"},
    {"POLAR NIGHT","BOLTS PASS THROUGH DARK STONE"},
    {"GLASS JAW","AIM FOR A CORNER"},
    {"FROZEN RAIN","CUT ACROSS THE FALLS"},
    {"LITTLE BERGS","TRY A HIGH ARC OVER THE ICE"},
    {"DEEP FREEZE","OPEN THE TOP OR BOTTOM SEAM"},
    {"THUNDER SNOW","CHAIN THE HIDDEN BOLTS"},
    {"FIRST SKIP","CHANGE BOUNCE THEN BANK LOW"},
    {"UP AND UNDER","A FLOOR SKIP CAN CLIMB"},
    {"BACKSPIN","BANK OFF THE BACK WALL"},
    {"STONE UMBRELLA","DROP ONE UNDER THE ROOF"},
    {"DOUBLE DIP","TRY TWO BOUNCES"},
    {"SUGAR BOWL","THE CEILING IS A SPRINGBOARD"},
    {"RABBIT RUN","SPLIT THE LOW AND HIGH ROUTES"},
    {"TIDAL CAVE","A BLOOM HIDES IN THE SURF"},
    {"PINBALL PIER","REBOUND THROUGH THE PIERS"},
    {"HALF PIPE","LOOK BELOW THE LEDGE"},
    {"WRONG WAY","THROW PAST THE TARGET"},
    {"THE BIG SKIP","START THE PARADE FROM THE END"},
    {"BLUE MOON","TEAL PEARLS ALL BURST TOGETHER"},
    {"CORAL KEY","FIND THE EXPOSED PEARL"},
    {"TIDE POOLS","A PEARL CAN WAKE A FLOWER"},
    {"STARFISH","OPEN THE CENTRE OF THE REEF"},
    {"SUNLESS SEA","THE LOWEST POOL HAS A KEY"},
    {"MESSAGE BOTTLE","A BANK SHOT CAN OPEN THE NECK"},
    {"MIRROR FISH","PAIRS CAN REACH THROUGH WALLS"},
    {"CURLING WAVE","RIDE A ROW OF SPARKS"},
    {"HIDDEN CHOIR","LISTEN FOR THREE ECHOES"},
    {"SALT CROWN","CHIP A HOLE IN THE CROWN"},
    {"MANTA RAY","TIP THE WINGS TOGETHER"},
    {"PEARL PARADE","TURN THE WHOLE REEF ON"},
    {"BRIGHT EMBERS","IGNITE THE BOTTOM BRANCH"},
    {"TIGER LILY","A BOLT CAN START A RELAY"},
    {"CROOKED PATH","CLIP THE FLOWER FROM ABOVE"},
    {"RISING SAP","CARVE AN UPPER ROUTE"},
    {"FIRE OPAL","CHOOSE A PEARL TO OPEN"},
    {"GOLDEN RAIN","CUT TWO ROWS OF RAIN"},
    {"LAST LIGHT","FIND THE FAINT SPARK BELOW"},
    {"SUNFLOWER","WAKE THE RING OF PETALS"},
    {"HEARTBEAT","CUT INTO THE DOUBLE SHELL"},
    {"SKY PARADE","TRY THE HIGH AND LOW FUSES"},
    {"AFTERGLOW","LEAVE A LITTLE SPARK"},
    {"DAYBREAK","LIGHT THE GREAT SUNROOT"},
    {"FIRST CAP","ONE CHEVRON NEEDS A BOUNCE"},
    {"SIDE POCKET","BANK OFF THE SIDE OF A NEST"},
    {"TRIPOD","CLIP A FOOT OR GO OVER"},
    {"FLIP BOOK","A BANK CARRIES THROUGH FLOWERS"},
    {"SEESAW","LEAN ON THE LONG EDGE"},
    {"CRAB WALK","THE BACK WALL RETURNS A TOSS"},
    {"RAIN BOOTS","SKIP FROM MOSS INTO THE GAP"},
    {"HAT RACK","CHOOSE A PEG TO BANK FROM"},
    {"FLYING FISH","SKIP INTO THE PINK PAIR"},
    {"DRUM ROLL","BANK INTO THE BOLT"},
    {"SAND DOLLAR","CHIP THE RIM FROM TWO SIDES"},
    {"HOP PARADE","FIND A BANK INTO THE PEARLS"},
    {"ONE TWO","FREE ALL ONES BEFORE TWOS"},
    {"STAGGER","MATCH THE LIT NUMBERS FIRST"},
    {"DOWNBEAT","NEXT WAVE CAN FREE THE NEXT SET"},
    {"LEAP YEAR","CROSS THE ARCH TWICE"},
    {"DOVETAIL","THE BOTTOM PAIR SHARE A LEDGE"},
    {"CAKE SLICE","CUT THE CLAY ON YOUR WAY UP"},
    {"COIL","WORK FROM OUTSIDE IN"},
    {"SHY VIOLET","KEEP THE FLOWER FOR THREE"},
    {"TELEGRAM","WAIT TO SEND THE ROW FLASH"},
    {"ROPE BRIDGE","CROSS HIGH THEN SPLIT BELOW"},
    {"FOUR WINDS","CHOOSE THE ORDER INSIDE EACH SET"},
    {"LAST CHIME","LINE UP THE FIRST TWO BEATS"},
    {"NEEDLE","BLUE ARROWS LIGHT A COLUMN"},
    {"CROSS STITCH","JOIN A COLUMN TO A ROW"},
    {"BOOKENDS","READ DOWN EITHER EDGE"},
    {"ZIPPER","BREAK THE MIDDLE TEETH"},
    {"DANGLERS","PULL ONE THREAD OR BOTH"},
    {"BRANCH LINE","FOLLOW BOTH ARMS OF THE T"},
    {"KITE STRING","THE LOW BOLT REACHES THE SKY"},
    {"HERRINGBONE","OPEN THE SPINE FROM EITHER END"},
    {"WIND CHIME","SOUND THE TWO BANKED NOTES"},
    {"HEM AND HAW","THE FLOWER OPENS A SECOND COLUMN"},
    {"BOBBIN","TRY A DROP BETWEEN THE LOOPS"},
    {"NIGHT WEAVER","MEET THE BOLT AT THE CROSSING"},
    {"OVERHANG","HOOK A TOSS AROUND THE LIP"},
    {"SPLIT LEVEL","GO LOW TO SKIP THE ICY STAIR"},
    {"WISHBONE","WEDGE A TOSS BETWEEN THE ARMS"},
    {"HIDE AND SEEK","FIND A SIDE DOOR TO THE POCKET"},
    {"BELL CURVE","DROP A BANK INSIDE THE BELL"},
    {"LONG DIVIDE","USE THE MIDPOINT AS A SPRING"},
    {"WATER CLOCK","THREAD ONE SHOT THROUGH THE WAIST"},
    {"SHORE LEAVE","LAUNCH UNDER THE PIER"},
    {"MOUNTAIN PASS","BANK DOWN THE FAR SLOPE"},
    {"CORKSCREW","A SHALLOW SPIN OPENS THE CORE"},
    {"BIRDSONG","DIVIDE THE LOWER NESTS"},
    {"SWITCHYARD","A ROW FLASH OPENS THE FAR TRACK"},
    {"TWO TAPS","TWO CHEVRONS NEED TWO BANKS"},
    {"WALL FLOWERS","BANK TWICE INTO A BLOOM"},
    {"CUSHION","BOUNCE FROM A PUFF TO THE FLOOR"},
    {"ARCADE","TRY A PAIR OF HIGH BANKS"},
    {"CATCH AND DROP","SINK THE SECOND BANK INTO CLAY"},
    {"FIDDLEHEAD","HOOK TWO OFF THE CURL"},
    {"WATER WHEEL","A TWIN BANK POWERS BOTH PEARLS"},
    {"SKIPPING ROPE","ONE BANK OR TWO FOR THE LOW PAIR"},
    {"BLUE SAIL","SHAVE THE ICE THEN BANK INSIDE"},
    {"TWO BY TWO","SAVE THE COLUMN FOR TWO BANKS"},
    {"DOUBLE VISION","ALIGN THE BOLT WITH A SECOND BANK"},
    {"TWIN COMETS","TRACE A DOUBLE BANK TO EACH TAIL"},
    {"EARLY TIDE","POP ONE TO WAKE TWO IN THE SURF"},
    {"SLEEPY REEF","OPEN BOTH ONES BEFORE THE PEARLS"},
    {"SUNDIAL","START AT THE SHORTEST HAND"},
    {"BACKWASH","LEAVE THE LOW FLOWERS FOR LAST"},
    {"THREE SHELLS","CHASE THE NUMBERS AROUND THE ROCKS"},
    {"TURNING KEY","WAKE THE FAR SIDE WITH A PEARL"},
    {"COAST GUARD","CONNECT A LOW ROW TO A HIGH PAIR"},
    {"DEEP CURRENT","ALTERNATE HIGH AND LOW BANKS"},
    {"CORAL FAN","PICK WHICH BLOOM STARTS THE FAN"},
    {"MOON POOL","THE PEARLS CAN OPEN BOTH LIDS"},
    {"FLOODGATES","TIME THE BOLT TO RELEASE THREE"},
    {"HIGH WATER","LINE UP THE LAST TWO WAVES"},
    {"FORKED LIGHT","FIRE A COLUMN THROUGH TWO BOLTS"},
    {"CROSS ROADS","BANK AT THE JUNCTION"},
    {"SISTERS","BANK FOR BOTH SISTERS TOGETHER"},
    {"SKY RIVER","HIT A HIGH BOLT FROM BELOW"},
    {"CROW FEET","CRACK THE CENTRE TO OPEN THREE ARMS"},
    {"ORIGAMI","UNFOLD THE WINGS IN ORDER"},
    {"PEAK TO PEAK","ARC OVER THE FIRST SUMMIT"},
    {"STORM FRONT","PICK A ROW TO STRIP THE CLOUD"},
    {"SPLIT SECOND","TIME THE FAR FLASH AFTER THE ONES"},
    {"THREE KEYS","CHOOSE A BANK FOR EACH COLUMN"},
    {"SNOW GLOBE","START ABOVE THE HOLLOW ICE"},
    {"AFTER THE RAIN","FOLLOW THE LIGHT TO THE FAR LEDGE"},
    {"ROOST","PAIR THE LOW PERCHES"},
    {"HALO","A BANKED BLOOM REACHES THE TIP"},
    {"CLOUD BREAK","ENTER FROM ABOVE OR SPLIT THE BASE"},
    {"NARROW WINDOW","SKIP LOW OR THREAD THE WINDOW"},
    {"WAKE UP CALL","THE LAST WAVE RUNS VERTICALLY"},
    {"AURORA","A LONG SKIP CAN LIGHT BOTH ENDS"},
    {"DAWN CHORUS","ALIGN THE PAIRS WITH THEIR BOLTS"},
    {"HORIZON","BANK FROM THE EDGE OF THE GLASS"},
    {"BREAK OF DAY","FIND THE LATE BLOOM UNDER THE ARCH"},
    {"SUN SHOWER","STRIKE THE LOW ROW AFTER GROUP ONE"},
    {"DAYSTAR","BANK THE PEARLS INTO THE INNER RING"},
    {"ALL TOGETHER","PASS THE SPARK FROM ONE TO THREE"}
};
constexpr int countRooms=sizeof(rooms)/sizeof(rooms[0]);
inline string roomID(int i){return to_string(i/12+1)+"-"+to_string(i%12+1);}
inline Board makeRoom(int n){
    Board b;
    char map[20][13]{};
    auto put=[&](int x,int y,char c){map[x][y]=c;};
    auto rect=[&](int x,int y,int w,int h,char c='r'){
        for(int i=x;i<x+w;i++)for(int j=y;j<y+h;j++)put(i,j,c);
    };
    auto nest=[&](int x,int y,char c='r'){rect(x-1,y-1,3,3,c);put(x,y,'o');};
    auto puff=[&](int x,int y){put(x,y,'o');};
    auto flower=[&](int x,int y){put(x,y,'f');};
    auto pearl=[&](int x,int y){put(x,y,'p');};
    auto bolt=[&](int x,int y){put(x,y,'z');};
    auto star=[&](int x,int y){put(x,y,'*');};
    auto stone=[&](int x,int y,int w,int h){rect(x,y,w,h,'#');};
    auto ice=[&](int x,int y,int w,int h){rect(x,y,w,h,'H');};
    auto cap=[&](int x,int y){put(x,y,'b');};
    auto twin=[&](int x,int y){put(x,y,'B');};
    auto one=[&](int x,int y){put(x,y,'1');};
    auto two=[&](int x,int y){put(x,y,'2');};
    auto three=[&](int x,int y){put(x,y,'3');};
    auto column=[&](int x,int y){put(x,y,'v');};
    switch(n){
    // Moss Lanterns
    case 0:nest(6,10);nest(13,8);nest(17,11);flower(15,9);star(13,5);break;
    case 1:nest(7,11);nest(12,9);nest(17,7);star(9,11);break;
    case 2:nest(6,5);nest(11,10);nest(16,5);star(14,9);rect(4,8,4,1);break;
    case 3:nest(9,9);nest(14,9);nest(17,6);flower(7,9);flower(10,9);flower(13,9);flower(15,7);star(15,5);break;
    case 4:rect(6,7,12,4);puff(7,8);puff(11,9);puff(16,8);star(13,8);flower(10,7);break;
    case 5:rect(6,5,12,2);rect(6,7,2,6);rect(16,7,2,6);puff(7,10);puff(16,11);puff(12,5);star(12,9);break;
    case 6:nest(5,11);nest(9,6);nest(13,11);nest(17,5);flower(11,8);star(14,4);break;
    case 7:for(int x=6;x<19;x+=4)rect(x,6+x%3,2,7-x%3);puff(7,8);puff(11,11);puff(14,9);puff(18,9);star(16,11);break;
    case 8:rect(7,4,10,7);for(int i=0;i<4;i++)flower(7+3*i,9-i);puff(8,5);puff(11,8);puff(14,6);puff(17,11);star(15,9);break;
    case 9:rect(7,4,11,8);rect(9,6,7,4,'.');puff(7,6);puff(12,10);puff(17,7);puff(11,4);star(13,7);flower(14,10);break;
    case 10:for(int i=0;i<4;i++){rect(6+i*3,3,2,4+i);nest(6+i*3,7+i);}star(9,4);star(17,11);break;
    case 11:rect(6,4,13,9);for(int i=0;i<5;i++){flower(6+3*i,8);puff(6+3*i,i%2?10:6);}flower(12,5);star(9,12);star(16,4);break;
    // Honey Vault
    case 12:nest(8,10);nest(15,9);stone(11,6,1,7);puff(11,5);star(17,11);break;
    case 13:stone(7,8,1,5);stone(13,8,1,5);nest(10,10);nest(16,10);nest(13,5);star(5,11);break;
    case 14:rect(6,7,13,5);stone(10,7,1,5);stone(15,7,1,5);puff(8,9);puff(12,10);puff(17,9);flower(9,9);flower(14,9);star(11,6);break;
    case 15:stone(7,6,9,1);stone(15,7,1,5);nest(12,9);nest(6,4);nest(18,10);star(14,11);break;
    case 16:for(int x=7;x<19;x+=5){stone(x,6,1,7);nest(x+1,9);puff(x,5);}star(10,11);star(15,6);break;
    case 17:for(int i=0;i<4;i++){stone(6+3*i,12-2*i,3,1);nest(7+3*i,10-2*i);}flower(14,7);star(18,10);break;
    case 18:stone(7,6,1,7);stone(18,6,1,7);rect(8,8,10,5);puff(10,10);puff(15,11);puff(13,8);flower(14,9);star(17,9);break;
    case 19:stone(6,3,8,1);rect(9,4,3,9);for(int y=4;y<13;y+=3)flower(10,y);puff(11,5);nest(16,5);nest(16,11);star(8,6);break;
    case 20:rect(6,4,12,8);stone(9,6,6,4);puff(7,8);puff(11,5);puff(16,9);puff(11,11);star(15,5);flower(13,11);break;
    case 21:for(int i=0;i<3;i++){stone(7,4+i*3,10,1);puff(10+i*2,5+i*3);flower(8+i*2,6+i*3);}nest(18,7);star(6,11);star(17,4);break;
    case 22:rect(7,3,10,10);stone(10,3,1,10);stone(15,6,1,4);for(int y=3;y<=12;y+=3)flower(9,y);puff(8,5);puff(11,8);puff(13,11);puff(17,6);star(14,4);break;
    case 23:rect(6,4,13,8);stone(11,3,2,10);for(int x:{7,10,13,16}){flower(x,x<11?6:9);puff(x,x<11?8:7);}puff(16,11);star(8,11);star(15,4);break;
    // Frost Bells
    case 24:nest(8,10,'H');nest(15,8,'H');ice(12,6,2,5);puff(13,9);star(17,6);break;
    case 25:ice(6,7,13,6);puff(8,10);puff(12,8);puff(16,11);flower(13,10);star(17,8);break;
    case 26:ice(8,3,6,10);puff(11,4);puff(10,8);puff(12,11);flower(8,7);flower(9,9);flower(10,11);nest(17,9);star(16,5);break;
    case 27:ice(6,6,13,5);bolt(6,8);puff(9,8);puff(14,8);puff(17,8);puff(12,5);star(17,6);break;
    case 28:for(int x=7;x<19;x+=3)ice(x,4,2,8);rect(6,8,13,1);bolt(7,8);puff(8,5);puff(11,8);puff(14,11);puff(17,6);star(17,10);break;
    case 29:ice(6,9,13,4);stone(10,8,7,1);nest(13,5);puff(8,11);puff(12,11);puff(17,10);flower(10,10);star(15,11);break;
    case 30:stone(11,2,2,11);ice(6,4,5,9);bolt(8,5);bolt(9,10);puff(16,5);puff(17,10);puff(8,8);star(14,10);star(7,3);break;
    case 31:ice(7,4,11,3);ice(7,10,11,3);stone(16,7,2,3);puff(9,5);puff(12,11);puff(16,5);puff(15,9);star(17,11);flower(13,6);break;
    case 32:for(int i=0;i<5;i++){ice(6+i*3,3,1,4+i);puff(6+i*3,7+i);}bolt(8,8);bolt(15,5);flower(13,8);star(12,3);star(9,11);break;
    case 33:nest(6,7,'H');nest(10,4,'H');nest(10,11,'H');nest(15,8,'H');nest(18,11,'H');star(15,4);flower(12,7);break;
    case 34:ice(6,4,13,9);stone(10,6,5,5);bolt(8,6);bolt(14,11);puff(9,9);puff(11,5);puff(17,7);puff(16,11);star(7,12);star(15,5);flower(15,6);flower(16,8);flower(16,11);break;
    case 35:ice(6,3,13,10);for(int y:{5,8,11}){bolt(8,y);flower(15,y);puff(12,y);puff(17,y);}flower(6,8);star(11,3);star(9,12);break;
    // Skipstone Bay
    case 36:stone(5,2,1,8);stone(6,9,6,1);nest(14,6);nest(17,10);star(10,11);break;
    case 37:stone(6,2,1,8);stone(7,9,4,1);nest(13,4);nest(16,8);nest(10,11);star(9,6);break;
    case 38:stone(12,4,1,9);stone(13,4,4,1);nest(15,7);nest(8,10);nest(17,11);star(9,4);break;
    case 39:stone(7,7,10,1);stone(11,8,1,5);nest(8,10,'H');nest(14,10);nest(13,4);star(17,9);break;
    case 40:stone(6,2,1,7);stone(13,7,1,6);nest(10,5);nest(9,10);nest(17,8);star(15,4);break;
    case 41:stone(7,7,2,6);stone(15,6,2,7);ice(9,8,6,5);puff(10,10);puff(13,11);nest(18,8);puff(8,5);star(11,7);break;
    case 42:stone(7,5,8,2);stone(11,9,5,1);nest(9,3);nest(8,10);nest(17,7);puff(14,11);star(12,8);break;
    case 43:stone(6,2,1,8);stone(7,9,8,1);rect(10,10,9,3);flower(13,11);flower(15,9);flower(16,7);puff(17,5);puff(14,7);puff(17,11);star(14,6);break;
    case 44:for(int i=0;i<3;i++){stone(7+4*i,i%2?3:8,1,5);nest(9+4*i,i%2?10:5);}puff(17,11);star(9,11);star(13,5);break;
    case 45:stone(6,6,11,1);stone(10,9,1,4);ice(11,10,7,3);bolt(8,11);puff(12,11);puff(16,9);puff(14,4);star(12,8);break;
    case 46:stone(9,5,1,8);stone(10,5,6,1);rect(10,6,5,6);puff(11,7);puff(13,10);nest(17,8);nest(6,10);star(12,3);break;
    case 47:stone(7,5,1,8);stone(8,5,7,1);rect(8,6,11,7);for(int x=9;x<19;x+=3){flower(x,8);puff(x,10);}flower(17,6);puff(15,4);star(10,10);star(6,4);break;
    // Echo Reef
    case 48:stone(12,2,1,11);pearl(9,7);pearl(15,9);nest(17,9);nest(6,11);star(14,7);break;
    case 49:stone(10,2,1,11);ice(6,6,4,7);pearl(8,9);for(int y:{5,10}){nest(16,y);pearl(14,y);}puff(7,5);star(17,10);break;
    case 50:stone(12,2,1,11);nest(7,5);nest(9,10);pearl(9,6);pearl(14,11);flower(16,9);flower(16,6);puff(17,4);puff(18,9);star(7,9);break;
    case 51:ice(6,5,12,6);pearl(11,8);for(int x:{7,16})for(int y:{5,10}){puff(x,y);pearl(x+(x<11?2:-2),y);}puff(12,4);star(18,7);break;
    case 52:stone(6,2,1,8);stone(12,2,2,11);ice(8,8,4,5);pearl(10,11);pearl(16,6);pearl(15,11);puff(17,4);puff(18,11);puff(9,8);star(14,7);break;
    case 53:stone(9,5,1,8);stone(10,5,6,1);ice(10,6,6,7);pearl(12,9);pearl(6,4);puff(11,7);puff(14,11);nest(18,6);star(8,11);break;
    case 54:stone(12,2,2,11);for(int y:{5,10}){nest(8,y,'H');nest(17,y,'H');pearl(15,y);}pearl(10,8);puff(6,7);star(9,3);star(17,7);break;
    case 55:ice(6,3,13,10);bolt(7,9);pearl(16,9);pearl(13,5);bolt(10,5);puff(9,5);puff(17,5);puff(11,11);puff(17,10);star(7,3);star(14,12);break;
    case 56:stone(9,2,1,11);ice(6,4,3,9);pearl(8,11);for(int y:{4,8,12}){pearl(13,y);flower(16,y);puff(18,y);}puff(7,5);star(7,8);break;
    case 57:for(int x=6;x<19;x+=3){ice(x,4,2,8);puff(x,5);puff(x+1,10);}pearl(8,8);pearl(13,8);pearl(17,8);star(8,4);star(15,12);break;
    case 58:stone(7,7,10,1);stone(12,2,1,5);stone(12,8,1,5);nest(8,4,'H');nest(8,10,'H');pearl(10,8);pearl(15,5);pearl(15,11);puff(17,4);puff(17,10);star(6,6);star(16,7);break;
    case 59:ice(6,3,13,10);stone(10,3,1,10);for(int y:{4,8,12}){pearl(12,y);bolt(14,y);puff(17,y);puff(8,y);}pearl(9,7);star(6,11);star(17,6);flower(16,8);break;
    // Sunroot
    case 60:ice(6,6,13,7);stone(11,5,1,6);for(int x:{7,10,13,16}){flower(x,11);puff(x,9);}puff(17,6);flower(16,8);nest(9,4);star(14,7);star(6,4);break;
    case 61:rect(6,3,13,10);ice(7,4,6,8);for(int y:{4,7,10}){flower(15,y);puff(17,y);}bolt(9,10);puff(8,5);puff(11,8);star(18,12);star(13,3);break;
    case 62:stone(6,5,1,8);stone(7,5,6,1);ice(9,10,10,3);bolt(11,11);flower(15,11);flower(15,8);nest(17,6);puff(14,11);puff(13,6);puff(18,11);star(14,6);break;
    case 63:ice(6,3,13,10);stone(10,7,1,6);stone(14,2,1,6);puff(8,4);puff(12,6);puff(8,11);puff(16,10);puff(17,5);flower(13,9);flower(15,9);flower(16,7);bolt(8,5);star(13,12);star(18,7);break;
    case 64:stone(11,2,2,11);ice(6,3,5,10);pearl(9,5);pearl(9,11);pearl(14,7);pearl(17,10);flower(16,5);puff(17,3);puff(15,9);puff(18,12);puff(7,8);star(6,4);star(10,8);break;
    case 65:for(int x=6;x<19;x+=2){ice(x,3,1,10);puff(x,x%4?5:10);}stone(10,3,1,10);bolt(8,5);bolt(8,10);nest(6,8);star(15,5);star(17,10);break;
    case 66:stone(7,6,1,7);stone(8,6,7,1);ice(8,7,11,6);pearl(10,11);pearl(17,4);flower(14,4);puff(9,9);puff(13,10);puff(16,8);puff(11,4);star(6,5);star(16,12);break;
    case 67:ice(6,3,13,10);stone(10,6,5,4);for(int x=7;x<=16;x+=3){flower(x,5);flower(x,10);}flower(8,7);flower(16,8);puff(9,3);puff(15,3);puff(13,12);puff(18,10);puff(6,12);star(7,8);star(18,5);break;
    case 68:ice(6,3,13,10);stone(10,4,1,8);stone(15,4,1,8);pearl(8,9);pearl(13,7);bolt(12,8);puff(9,5);puff(12,10);puff(16,4);puff(18,8);puff(17,11);flower(16,6);flower(16,10);flower(17,8);star(6,12);star(14,5);break;
    case 69:ice(6,3,13,10);stone(7,7,11,1);for(int y:{4,10}){bolt(9,y);pearl(14,y);puff(17,y);puff(11,y);}flower(16,5);flower(16,9);puff(7,6);puff(8,12);star(13,12);star(13,3);break;
    case 70:stone(10,2,1,11);ice(6,3,4,10);rect(11,3,8,10);pearl(9,6);pearl(14,4);pearl(17,11);flower(13,6);flower(13,9);flower(15,11);puff(8,4);puff(8,10);puff(12,4);puff(12,11);puff(17,9);star(7,7);star(17,4);break;
    case 71:rect(6,3,13,10);ice(6,3,4,10);stone(10,3,1,10);pearl(9,9);pearl(12,11);
        for(int x:{12,15,18}){flower(x,4);flower(x,10);puff(x,6);puff(x,12);}
        flower(18,7);bolt(15,4);puff(8,5);puff(8,11);star(7,8);star(16,8);break;
    // Spring Caps
    case 72:nest(7,10);cap(12,7);cap(17,11);star(14,9);break;
    case 73:nest(9,8);nest(16,6);cap(6,5);cap(13,11);cap(18,10);star(11,5);break;
    case 74:stone(8,10,1,3);stone(13,7,1,6);stone(17,9,1,4);cap(7,8);puff(10,11);cap(12,4);puff(15,9);cap(18,6);star(16,12);break;
    case 75:rect(6,9,6,4);rect(14,4,5,4);cap(7,10);puff(6,5);cap(11,6);cap(15,6);flower(14,8);cap(17,10);star(10,12);break;
    case 76:stone(8,7,9,1);stone(12,8,1,4);cap(6,11);puff(8,4);cap(10,9);cap(14,5);puff(16,11);cap(18,8);star(11,3);break;
    case 77:ice(9,5,2,7);ice(14,7,2,6);cap(7,4);puff(8,10);cap(12,8);puff(13,4);cap(16,11);cap(18,5);star(10,6);break;
    case 78:stone(7,3,2,6);stone(14,6,4,1);cap(5,6);puff(8,11);cap(11,8);cap(14,4);cap(15,10);puff(18,8);star(12,12);break;
    case 79:for(int x=6;x<19;x+=3)stone(x,6+x%4,1,2);cap(6,5);puff(7,11);cap(10,4);cap(11,10);puff(14,7);cap(16,4);cap(18,11);star(13,12);break;
    case 80:rect(6,8,13,5);cap(7,9);cap(8,4);puff(11,7);cap(12,11);cap(16,9);puff(18,5);flower(13,9);flower(15,11);star(10,10);star(15,4);break;
    case 81:ice(7,4,4,6);stone(15,7,1,6);bolt(9,8);cap(7,5);puff(6,11);cap(13,8);cap(12,4);cap(18,8);nest(17,4);star(13,11);break;
    case 82:rect(8,4,9,8);rect(10,6,5,4,'.');ice(11,4,3,2);cap(6,7);cap(8,11);puff(9,4);cap(12,8);cap(15,11);puff(16,5);cap(18,8);star(13,5);break;
    case 83:stone(12,4,1,9);ice(6,7,5,6);cap(6,5);cap(7,11);puff(10,8);cap(11,4);pearl(9,11);pearl(15,10);cap(17,11);cap(14,7);nest(17,4);star(7,7);star(18,7);break;
    // Chime Steps
    case 84:one(7,10);one(15,5);two(9,5);two(17,11);star(12,8);break;
    case 85:rect(8,7,8,2);one(12,5);two(6,8);two(16,11);three(10,11);three(18,5);star(13,8);break;
    case 86:one(7,8);flower(9,8);two(11,8);flower(12,8);three(14,8);puff(8,4);nest(16,11);star(17,4);break;
    case 87:stone(9,6,6,1);rect(10,7,4,6);one(7,11);one(16,4);two(6,5);two(17,10);three(12,4);three(11,10);star(14,9);break;
    case 88:stone(7,9,5,1);stone(14,7,4,1);one(9,11);one(14,11);two(8,5);two(17,5);three(6,8);three(12,7);star(18,11);break;
    case 89:for(int x=7;x<19;x++)rect(x,12-(x-7)/2,1,1+(x-7)/2);one(10,10);one(17,9);two(6,5);two(13,6);three(7,12);three(16,4);star(14,11);break;
    case 90:ice(9,5,7,6);one(6,4);one(18,11);two(8,11);two(17,4);three(10,6);three(14,9);puff(12,3);star(11,10);break;
    case 91:rect(6,4,4,5);rect(13,7,6,6);one(8,5);one(13,11);two(6,11);two(16,4);three(11,6);three(17,10);flower(14,9);star(15,12);break;
    case 92:stone(10,8,1,5);stone(15,4,1,6);one(8,4);one(14,11);two(6,10);two(12,5);bolt(9,7);three(13,7);three(18,7);nest(18,11);star(16,3);break;
    case 93:ice(6,6,13,2);stone(13,8,1,5);one(8,4);one(17,4);two(10,10);two(16,11);three(6,9);three(12,6);three(18,8);star(9,7);break;
    case 94:for(int x:{7,16})for(int y:{5,10})rect(x-1,y-1,3,3);one(7,5);one(16,10);two(7,10);two(16,5);three(11,4);three(12,11);cap(12,7);star(6,7);star(18,9);break;
    case 95:rect(7,3,3,10);ice(13,6,5,7);one(8,5);one(11,11);two(7,10);two(16,11);flower(13,11);three(11,4);three(17,6);cap(6,7);star(14,8);star(18,3);break;
    // Sky Loom
    case 96:stone(8,6,9,1);column(11,4);puff(11,8);puff(11,12);nest(17,10);nest(6,5);star(15,4);break;
    case 97:ice(8,4,3,9);column(9,9);bolt(9,5);puff(9,12);puff(16,5);nest(13,10);nest(6,7);cap(18,11);star(12,4);break;
    case 98:stone(10,5,5,6);for(int x:{8,16}){column(x,x==8?5:10);puff(x,x==8?11:4);}nest(12,3);puff(12,12);cap(6,8);puff(18,8);star(13,8);flower(15,8);break;
    case 99:for(int i=0;i<5;i++)ice(6+3*i,i%2?7:4,1,6);column(12,7);puff(12,3);puff(12,11);puff(7,5);cap(8,11);puff(16,8);puff(18,4);star(14,10);break;
    case 100:for(int x:{7,12,17})rect(x-1,3,3,7);column(7,7);column(17,4);puff(7,4);puff(7,11);puff(17,9);puff(11,5);cap(12,10);cap(15,12);star(13,7);break;
    case 101:stone(7,8,10,1);ice(11,4,4,4);column(13,5);bolt(13,10);puff(13,3);puff(9,10);puff(18,10);nest(7,4);cap(6,11);nest(17,5);star(10,6);break;
    case 102:rect(7,8,12,5);bolt(10,10);column(16,10);puff(16,4);puff(13,10);puff(18,8);cap(8,11);puff(7,5);cap(12,4);star(15,12);break;
    case 103:for(int i=0;i<4;i++){stone(7+i*3,5+i,2,1);rect(7+i*3,6+i,2,4);}column(11,10);puff(11,4);puff(11,8);nest(6,10);cap(8,3);puff(14,9);cap(16,5);puff(18,11);star(13,12);break;
    case 104:ice(6,5,5,5);stone(15,7,4,1);column(8,7);column(17,4);cap(8,3);cap(17,11);puff(7,11);puff(12,5);nest(13,11);puff(18,8);star(10,9);break;
    case 105:rect(6,6,13,5);column(10,10);flower(10,6);column(13,6);puff(10,3);puff(13,12);cap(7,7);puff(6,12);nest(17,4);puff(17,9);star(15,11);break;
    case 106:ice(7,4,3,9);ice(15,4,3,9);stone(11,7,3,1);column(8,5);column(16,11);puff(8,9);puff(16,5);cap(11,11);puff(13,4);cap(18,8);puff(6,4);puff(14,9);star(9,12);break;
    case 107:stone(12,3,1,10);rect(6,5,6,7);rect(14,6,5,3);flower(16,8);column(10,10);bolt(10,6);column(16,6);puff(16,3);puff(16,11);puff(13,6);puff(7,4);cap(7,11);cap(11,3);puff(18,8);star(9,8);star(14,12);break;
    // Switchbacks
    case 108:stone(8,5,7,1);stone(8,6,1,4);nest(6,4);nest(11,8);puff(13,3);puff(7,12);cap(16,10);puff(18,5);star(12,11);break;
    case 109:ice(6,5,6,3);stone(11,8,7,1);nest(14,5);puff(7,6);puff(9,11);cap(11,3);puff(13,11);cap(18,6);star(17,11);break;
    case 110:for(int x=0;x<5;x++){stone(9+x,3+x,2,1);stone(9+x,11-x,2,1);}nest(7,7);puff(10,4);puff(11,10);cap(15,4);puff(15,9);column(15,5);puff(18,7);star(11,7);break;
    case 111:stone(9,4,1,9);stone(10,8,2,1);rect(10,9,5,4);flower(14,10);puff(6,5);cap(7,11);puff(11,6);puff(12,11);cap(15,4);puff(17,8);puff(18,12);star(13,9);break;
    case 112:stone(7,7,1,5);stone(8,5,2,2);stone(10,4,1,1);stone(13,4,1,1);stone(14,5,2,2);stone(16,7,1,5);cap(6,4);nest(10,10);cap(12,6);puff(14,11);puff(17,4);puff(18,9);star(6,11);break;
    case 113:stone(6,7,13,1);stone(11,4,1,3);stone(14,8,1,4);one(8,4);one(10,11);two(6,10);two(15,5);three(12,6);three(17,10);star(18,4);break;
    case 114:stone(7,5,4,1);stone(14,5,4,1);ice(10,6,5,5);stone(7,11,4,1);stone(14,11,4,1);puff(6,8);puff(10,3);cap(10,9);puff(13,6);puff(15,3);cap(17,8);puff(12,12);star(14,10);break;
    case 115:stone(6,3,1,6);stone(7,8,8,1);stone(14,5,1,3);rect(8,11,10,2);puff(6,11);cap(9,5);puff(11,11);puff(13,4);cap(15,10);puff(18,6);star(13,7);break;
    case 116:for(int i=0;i<5;i++){stone(7+i,11-i,1,2);stone(12+i,7+i,1,2);}nest(6,6);cap(9,10);puff(11,4);puff(12,9);column(12,5);cap(15,7);puff(17,3);puff(18,11);star(13,9);break;
    case 117:stone(8,4,9,1);stone(16,5,1,6);stone(10,10,6,1);stone(10,7,1,3);rect(11,6,5,4);puff(6,9);puff(9,5);cap(9,12);puff(13,8);puff(14,3);puff(15,12);cap(18,7);star(12,6);break;
    case 118:stone(8,7,3,1);stone(13,7,3,1);stone(11,9,2,4);nest(6,11);nest(9,4);nest(15,4);nest(18,11);cap(12,7);puff(9,10);puff(15,10);star(12,3);break;
    case 119:stone(7,6,5,1);stone(11,8,6,1);stone(15,2,1,6);ice(7,9,6,4);bolt(9,10);puff(18,10);puff(12,10);one(7,4);one(10,7);two(6,11);two(13,4);cap(17,5);star(11,12);star(16,9);break;
    // Twin Falls
    case 120:twin(7,10);twin(15,6);puff(11,4);puff(17,11);star(11,10);break;
    case 121:nest(8,5);flower(8,8);twin(10,10);puff(6,12);twin(14,4);cap(17,9);star(13,11);break;
    case 122:stone(10,7,1,6);twin(7,7);cap(7,11);puff(11,4);twin(13,10);puff(16,6);puff(18,11);star(15,3);break;
    case 123:stone(7,5,2,1);stone(12,4,2,1);stone(16,6,2,1);rect(8,9,9,3);twin(6,4);puff(8,10);twin(11,7);cap(14,11);twin(16,4);puff(18,9);star(10,12);break;
    case 124:rect(6,6,5,7);rect(14,4,4,9);twin(7,8);puff(9,4);cap(10,11);puff(14,6);twin(15,11);cap(18,4);star(12,8);break;
    case 125:stone(9,8,6,1);stone(14,4,1,4);twin(6,11);cap(7,5);puff(10,10);twin(11,5);puff(15,11);cap(17,7);puff(18,3);star(12,12);break;
    case 126:ice(9,4,3,7);pearl(9,6);pearl(16,9);twin(16,11);twin(18,8);cap(7,11);puff(6,4);twin(12,8);puff(14,4);star(11,12);break;
    case 127:stone(6,6,4,1);stone(12,6,6,1);nest(8,10);twin(6,8);cap(9,3);twin(12,11);puff(14,4);twin(16,9);puff(18,12);star(11,6);break;
    case 128:for(int i=0;i<5;i++)ice(9+i,3+i,1,9-i);puff(7,5);twin(8,11);cap(11,8);twin(13,4);puff(15,10);twin(17,6);puff(18,12);star(12,10);break;
    case 129:rect(7,4,3,9);stone(12,7,1,6);column(9,8);twin(9,4);twin(9,12);puff(6,9);twin(13,5);cap(14,11);puff(17,4);puff(18,9);star(11,6);break;
    case 130:ice(6,7,6,5);stone(15,4,1,9);bolt(10,9);twin(18,9);twin(7,9);cap(6,4);puff(10,5);puff(13,11);twin(14,3);puff(17,6);star(12,7);break;
    case 131:rect(7,4,11,3);rect(8,10,11,3);flower(10,6);flower(15,10);twin(7,6);twin(18,10);puff(8,11);twin(12,3);twin(13,8);cap(16,5);puff(6,9);star(11,12);star(18,4);break;
    // Tide Clocks
    case 132:one(7,9);pearl(9,10);pearl(16,5);two(17,7);two(11,11);three(7,4);three(14,10);star(12,5);break;
    case 133:ice(6,4,3,5);one(7,6);one(16,10);two(12,4);two(6,11);pearl(9,11);pearl(14,5);three(11,8);three(18,4);star(14,12);break;
    case 134:stone(11,6,2,4);one(10,4);one(14,10);two(6,8);two(17,5);three(8,12);three(16,8);cap(7,4);flower(15,6);star(13,3);break;
    case 135:rect(6,8,13,5);one(12,4);one(18,9);two(7,5);two(14,8);three(8,11);three(16,11);flower(10,10);flower(13,10);cap(10,7);star(16,4);break;
    case 136:for(int x:{7,12,17}){stone(x,7,1,2);ice(x-1,4,3,2);}one(6,10);one(16,4);two(8,5);two(13,11);three(11,4);three(18,10);twin(10,8);star(15,7);break;
    case 137:stone(11,5,2,8);rect(6,6,5,6);pearl(9,8);pearl(16,11);one(7,7);two(18,11);one(15,4);two(6,11);three(10,4);three(14,8);puff(18,6);star(8,12);break;
    case 138:ice(8,8,10,5);bolt(10,10);column(16,10);one(7,4);one(13,6);two(8,10);two(18,10);three(16,4);three(11,12);cap(6,8);star(14,9);break;
    case 139:stone(6,8,5,1);stone(13,6,6,1);ice(10,9,5,4);one(7,11);one(17,4);two(9,5);two(16,10);three(6,6);three(13,11);pearl(11,6);pearl(15,9);puff(12,3);star(18,12);break;
    case 140:rect(7,4,11,8);rect(9,6,7,4,'.');flower(12,10);flower(10,8);flower(14,8);one(6,4);one(17,10);two(8,8);two(16,7);three(12,4);three(8,12);cap(18,4);star(14,11);break;
    case 141:ice(7,5,10,7);rect(9,7,6,3,'.');pearl(8,6);pearl(15,10);one(6,11);one(15,4);two(9,4);two(17,11);three(11,8);three(13,12);twin(18,7);star(7,8);break;
    case 142:stone(9,4,1,6);stone(14,7,1,6);rect(10,8,4,5);one(7,5);one(17,8);two(12,4);two(8,11);three(11,10);three(18,10);bolt(12,10);cap(6,8);cap(16,4);star(15,12);break;
    case 143:rect(6,6,13,6);ice(7,8,4,2);stone(12,5,1,5);one(9,4);one(15,11);two(7,9);two(17,5);pearl(9,9);pearl(15,6);column(17,7);three(17,12);three(11,7);twin(6,4);puff(13,3);star(10,12);star(18,9);break;
    // Split Peaks
    case 144:stone(14,4,1,9);rect(6,5,5,7);column(9,8);for(int y:{5,11}){bolt(9,y);puff(18,y);}puff(6,9);cap(11,4);nest(12,11);twin(7,4);star(16,5);break;
    case 145:stone(11,5,6,1);ice(7,8,11,3);bolt(8,9);column(15,9);cap(15,3);cap(17,9);puff(6,5);puff(10,12);puff(12,7);twin(18,5);star(14,11);break;
    case 146:stone(9,6,1,7);stone(15,4,1,7);pearl(8,8);pearl(12,11);pearl(17,6);twin(14,11);twin(18,4);one(6,11);one(11,4);two(7,5);two(13,8);puff(18,11);star(10,10);break;
    case 147:stone(7,6,11,1);rect(8,7,5,6);ice(15,8,4,5);column(11,10);bolt(11,4);puff(7,4);puff(17,4);puff(6,11);cap(10,8);puff(14,11);twin(18,9);star(9,12);break;
    case 148:ice(9,4,7,7);flower(12,7);column(12,4);bolt(9,7);flower(15,7);puff(12,12);puff(18,7);puff(7,7);one(6,3);one(17,11);two(9,10);two(15,4);star(10,5);break;
    case 149:for(int i=0;i<4;i++){stone(7+i,4+i,1,2);stone(17-i,4+i,1,2);}rect(10,9,5,4);one(9,4);one(15,4);two(6,9);two(18,9);three(12,11);flower(12,8);cap(8,12);twin(16,12);star(12,4);break;
    case 150:stone(8,5,1,8);stone(16,4,1,9);rect(10,7,5,6);bolt(12,9);puff(18,9);cap(6,5);puff(6,11);puff(10,4);puff(10,11);cap(14,6);puff(14,11);star(17,3);break;
    case 151:ice(7,4,11,5);bolt(10,5);bolt(14,8);puff(16,5);puff(9,8);one(6,11);one(13,3);two(8,4);two(16,11);three(11,10);three(18,7);star(12,7);break;
    case 152:rect(7,6,12,6);stone(13,4,1,9);one(8,4);one(11,10);pearl(9,10);pearl(16,5);two(18,4);two(7,11);column(16,8);three(16,12);three(10,7);cap(14,9);star(11,4);break;
    case 153:for(int x:{7,12,17}){ice(x-1,6,3,4);column(x,7);puff(x,11);}twin(7,4);puff(12,3);cap(17,4);puff(10,8);puff(15,10);star(9,12);star(15,5);break;
    case 154:ice(7,4,11,9);rect(9,6,7,5,'.');stone(11,7,3,2);flower(12,5);pearl(8,6);pearl(16,11);cap(6,9);puff(8,12);one(10,4);one(15,5);two(10,9);two(18,8);three(13,11);star(17,3);star(7,5);break;
    case 155:stone(10,6,1,7);stone(15,3,1,7);rect(6,3,4,10);rect(11,7,4,6);column(8,8);bolt(8,5);column(17,5);cap(17,10);cap(13,5);one(6,11);one(12,9);two(9,4);two(16,12);twin(6,6);puff(18,3);star(11,12);star(14,8);break;
    // Morning Star
    case 156:stone(6,6,3,1);stone(11,8,3,1);stone(16,5,3,1);twin(7,4);one(8,11);one(13,11);two(11,5);two(17,8);puff(18,12);star(14,4);flower(10,11);break;
    case 157:rect(8,4,9,8);stone(10,6,5,4);flower(12,5);flower(15,5);twin(17,4);cap(9,5);puff(6,8);puff(9,11);puff(13,10);twin(17,11);puff(18,7);star(12,7);break;
    case 158:ice(6,4,4,7);rect(13,5,6,5);flower(14,9);stone(11,8,4,1);column(8,6);puff(8,11);puff(8,3);one(6,7);one(14,4);two(12,10);two(17,8);three(10,5);three(18,12);star(15,6);break;
    case 159:stone(7,3,1,4);stone(7,9,1,4);stone(13,6,1,5);nest(10,10);cap(6,5);puff(6,12);cap(11,4);puff(15,8);puff(17,4);puff(17,10);flower(16,8);star(10,7);break;
    case 160:rect(6,5,13,6);one(7,8);one(14,4);two(10,11);two(17,5);flower(12,9);bolt(14,10);column(17,10);three(17,8);three(17,12);cap(6,4);twin(9,5);star(13,7);break;
    case 161:stone(9,7,7,1);ice(8,8,9,5);pearl(9,10);pearl(16,5);cap(7,11);cap(18,4);twin(6,5);puff(10,4);puff(13,11);puff(14,6);puff(18,9);star(12,8);break;
    case 162:for(int i=0;i<3;i++){rect(6+i*3,4+i*3,7,2);bolt(8+i*3,4+i*3);}one(12,4);one(17,4);two(7,7);two(15,7);three(10,10);three(18,10);cap(6,11);twin(11,6);star(16,12);star(6,4);break;
    case 163:ice(6,7,13,2);stone(9,9,1,4);stone(14,3,1,4);twin(6,4);twin(10,8);twin(17,11);column(16,8);puff(16,4);puff(7,11);puff(11,4);cap(13,11);puff(18,7);star(13,6);break;
    case 164:stone(7,6,10,1);stone(16,7,1,3);rect(8,8,8,5);one(6,11);one(15,4);two(8,4);two(14,11);three(10,9);three(18,7);flower(13,9);flower(15,8);cap(11,4);twin(17,12);star(9,11);break;
    case 165:rect(6,4,13,9);ice(11,7,4,4);flower(10,6);column(8,6);bolt(8,10);column(16,10);one(7,4);one(13,5);two(18,10);two(10,10);three(16,4);three(6,12);puff(12,8);twin(18,7);star(14,12);break;
    case 166:ice(8,4,9,8);rect(10,6,5,4,'.');pearl(8,8);pearl(16,8);flower(12,10);cap(11,8);cap(17,6);one(6,4);one(14,11);two(7,11);two(14,4);three(10,5);three(18,10);star(12,12);star(9,7);break;
    case 167:rect(6,4,13,9);ice(9,7,6,4);one(7,5);one(10,11);pearl(9,11);pearl(16,5);two(7,11);two(18,5);column(16,7);bolt(16,10);three(12,10);three(18,10);twin(11,4);cap(6,8);puff(14,6);star(13,12);star(17,8);break;
    }
    for(int x=0;x<20;x++)for(int y=0;y<13;y++)if(map[x][y]&&map[x][y]!='.')b.put(x,y,map[x][y]);
    return b;
}
// A gold clear requires all sun shards at or below these throw counts.
inline constexpr int par[]={
    3,3,3,1,3,4,4,4,4,5,4,3,
    3,4,4,3,6,4,2,3,7,4,7,5,
    3,8,4,3,13,7,6,6,4,6,8,7,
    3,6,4,7,5,7,4,2,6,3,6,3,
    2,3,2,2,3,3,3,7,5,7,2,5,
    2,8,3,13,4,3,8,1,17,6,6,9,
    4,5,6,6,6,6,7,7,5,6,7,8,
    5,5,4,7,7,7,8,7,6,8,7,7,
    4,4,5,7,5,5,6,7,6,5,10,6,
    6,6,5,7,7,7,8,7,6,7,6,8,
    5,5,7,6,6,7,6,6,9,6,6,7,
    4,5,6,6,8,7,6,8,6,6,7,9,
    4,6,6,5,5,8,8,7,8,6,7,9,
    5,6,8,7,6,7,5,8,7,8,7,8
};
static_assert(sizeof(par)/sizeof(*par)==countRooms);
