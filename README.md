--------- PIXEL FIGHT ---------

-- GAME SUMMARY --
The aim of the game is for your team's colour to be the dominant colour shown on your and your opponents' UCFK4 screens.

-- Setting up --
Each player needs UCFK4 boards positioned facing each other so their IR LED/receiver windows can see each other. Once this setup has been achieved, power the boards. The screens will show a loading animation. To start the game, ONE player presses the start button, which causes the screens to print a countdown into the game.

-- How To Play --
<<<<<<< HEAD
Each player is a single flashing pixel contained within the 7x5 pixel screen of their UCFK4. The player can move their pixel around the board with the joystick; each pixel you leave behind turns into your colour (either ON or OFF). If the player pushes down on the joystick "towards the board," the mirrored pixel on the opponent's UCFk will be turned into the player's colour. Each game lasts 45 seconds, with the speed of the flashing blue LED indicating the timer. When time is up, the screens "drumroll" and the winner is revealed, with both UCFK4 screens showing the winner's colour. In the rare case of a tie, the screen will show a 50/50 split of colours. Both players press the start button to return to the loading animation to start a new game.

-- AI Statment of Use --
ChatGPT was used for assistance in the following contexts (some assistance it gave was removed in the final build of the game, which has been stated for transparency ):
- Helping eliminate bugs that came from the IR communication needed to sync game states across boards 
- Recommending ways to make the code more efficient when sending coordinates over IR
- Helping with debugging screen issues that came from manually making glyphs (removed in the final game, as the font library was used)
- Helping mass write comments for code in dense files (removed in final game, as comments were not readable and often misleading)

=======

You are a flashing pixel starting in the middle of your field, and your screen will be filled with your opponent's colour.

Use the joystick to move one step at a time, each pixel you leave behind turns into your colour (ON / OFF).

When you press the joystick down, you add or remove your opponent's colour, allowing you to take over their pixels.

The game lasts 45 seconds, with the blue LED indicating the timer. When time is up, the screens flash and the winner is revealed as the whole grid fills with their colour.

-- AI Statment of Use --

Chatgpt was used for debugging assistance.
>>>>>>> d5437beb9ee06292956e60f5759b5c93abf7cbe3

