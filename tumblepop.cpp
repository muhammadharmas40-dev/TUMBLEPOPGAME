#include <iostream>
#include <fstream>
#include <cmath>
#include <SFML/Graphics.hpp>
#include <SFML/Audio.hpp>
#include <SFML/Window.hpp>

using namespace sf;
using namespace std;

int screen_x = 1136;
int screen_y = 896;

void display_level(RenderWindow& window, char**lvl, Texture& bgTex, Sprite& bgSprite, Texture& blockTexture, Sprite& blockSprite, const int height, const int width, const int cell_size)
{
	window.draw(bgSprite);

	for (int i = 0; i < height; i += 1)
	{
		for (int j = 0; j < width; j += 1)
		{
			if (lvl[i][j] == '#')
			{
				blockSprite.setPosition(j * cell_size, i * cell_size);
				window.draw(blockSprite);
			}
		}
	}
}

int main()
{
	RenderWindow window(VideoMode(screen_x, screen_y), "Tumble-POP", Style::Resize);
	window.setVerticalSyncEnabled(true);
	window.setFramerateLimit(60);

	// Level specifics
	const int cell_size = 64;
	const int height = 14;
	const int width = 18;
	char** lvl;

	// Level and background textures and sprites
	Texture bgTex;
	Sprite bgSprite;
	Texture blockTexture;
	Sprite blockSprite;

	bgTex.loadFromFile("Data/bg.png");
	bgSprite.setTexture(bgTex);
	bgSprite.setPosition(0, 0);

	blockTexture.loadFromFile("Data/block1.png");
	blockSprite.setTexture(blockTexture);

	// Music initialisation
	Music lvlMusic;
	lvlMusic.openFromFile("Data/mus.ogg");
	lvlMusic.setVolume(20);
	lvlMusic.play();
	lvlMusic.setLoop(true);

	// ========================================
	// PLAYER DATA - SMALLER SIZE & SMOOTH PHYSICS
	// ========================================
	float player_x = 300;
	float player_y = 500;
	float speed = 250.0f;  // Smooth horizontal speed

	const float jumpStrength = -380.0f;  // Perfect jump height
	const float gravity = 980.0f;        // Realistic gravity
	float velocityY = 0.0f;
	float velocityX = 0.0f;  // For smooth acceleration
	float terminal_Velocity = 500.0f;

	const float acceleration = 1500.0f;  // How fast player speeds up
	const float deceleration = 1200.0f;  // How fast player slows down

	bool onGround = false;
	float offset_x = 0;
	float offset_y = 0;

	// ✅ SMALLER PLAYER SIZE (50% of original)
	int PlayerHeight = 50;  // Was 102
	int PlayerWidth = 48;   // Was 96

	bool facingRight = true;  // Track which direction player faces
	float rotationAngle = 0;  // For wall bounce rotation

	Texture PlayerTexture;
	Sprite PlayerSprite;

	if (PlayerTexture.loadFromFile("Data/player.png"))
	{
		PlayerSprite.setTexture(PlayerTexture);
		// Scale to smaller size
		Vector2u texSize = PlayerTexture.getSize();
		float scaleX = (float)PlayerWidth / texSize.x;
		float scaleY = (float)PlayerHeight / texSize.y;
		PlayerSprite.setScale(scaleX, scaleY);
		PlayerSprite.setOrigin(texSize.x / 2, texSize.y / 2);  // Center origin for rotation
	}

	PlayerSprite.setPosition(player_x + PlayerWidth/2, player_y + PlayerHeight/2);

	// Creating level array
	lvl = new char*[height];
	for (int i = 0; i < height; i += 1)
	{
		lvl[i] = new char[width];
	}

	// Initialize all to empty space
	for (int i = 0; i < height; i++)
	{
		for (int j = 0; j < width; j++)
		{
			lvl[i][j] = ' ';
		}
	}

	// TOP WALL (row 0)
	for (int j = 0; j < width; j++)
	{
		lvl[0][j] = '#';
	}

	// BOTTOM WALL (row 13)
	for (int j = 0; j < width; j++)
	{
		lvl[13][j] = '#';
	}

	// LEFT WALL (column 0)
	for (int i = 0; i < height; i++)
	{
		lvl[i][0] = '#';
	}

	// RIGHT WALL (column 17)
	for (int i = 0; i < height; i++)
	{
		lvl[i][17] = '#';
	}

	// TOP LEVEL PLATFORMS (Row 2)
	for (int j = 2; j <= 3; j++) lvl[2][j] = '#';
	for (int j = 6; j <= 11; j++) lvl[2][j] = '#';
	for (int j = 14; j <= 15; j++) lvl[2][j] = '#';

	// SECOND LEVEL (Row 4)
	for (int j = 3; j <= 5; j++) lvl[4][j] = '#';
	for (int j = 8; j <= 9; j++) lvl[4][j] = '#';
	for (int j = 12; j <= 14; j++) lvl[4][j] = '#';

	// THIRD LEVEL (Row 6-7)
	for (int j = 1; j <= 2; j++) lvl[6][j] = '#';
	for (int j = 4; j <= 6; j++) lvl[6][j] = '#';
	
	for (int j = 8; j <= 9; j++) lvl[7][j] = '#';
	lvl[6][8] = '#';
	lvl[6][9] = '#';
	lvl[5][8] = '#';
	lvl[5][9] = '#';
	
	for (int j = 11; j <= 13; j++) lvl[6][j] = '#';
	for (int j = 15; j <= 16; j++) lvl[6][j] = '#';

	// FOURTH LEVEL (Row 9)
	for (int j = 2; j <= 4; j++) lvl[9][j] = '#';
	for (int j = 7; j <= 10; j++) lvl[9][j] = '#';
	for (int j = 13; j <= 15; j++) lvl[9][j] = '#';

	// GROUND FLOOR (Row 11)
	for (int j = 1; j < width - 1; j++)
	{
		lvl[11][j] = '#';
	}

	Clock gameClock;
	float deltaTime = 0;

	Event ev;

	// Main loop
	while (window.isOpen())
	{
		deltaTime = gameClock.restart().asSeconds();
		if (deltaTime > 0.1f) deltaTime = 0.1f;  // Cap to prevent huge jumps

		// Event handling
		while (window.pollEvent(ev))
		{
			if (ev.type == Event::Closed)
			{
				window.close();
			}
		}

		if (Keyboard::isKeyPressed(Keyboard::Escape))
		{
			window.close();
		}

		// ========================================
		// SMOOTH HORIZONTAL MOVEMENT
		// ========================================
		float targetVelocityX = 0;

		// Determine target velocity based on input
		if (Keyboard::isKeyPressed(Keyboard::A) || Keyboard::isKeyPressed(Keyboard::S))
		{
			targetVelocityX = -speed;
			facingRight = false;
		}
		else if (Keyboard::isKeyPressed(Keyboard::D) || Keyboard::isKeyPressed(Keyboard::W))
		{
			targetVelocityX = speed;
			facingRight = true;
		}

		// Smoothly accelerate/decelerate
		if (targetVelocityX != 0)
		{
			// Accelerate towards target
			if (velocityX < targetVelocityX)
			{
				velocityX += acceleration * deltaTime;
				if (velocityX > targetVelocityX) velocityX = targetVelocityX;
			}
			else if (velocityX > targetVelocityX)
			{
				velocityX -= acceleration * deltaTime;
				if (velocityX < targetVelocityX) velocityX = targetVelocityX;
			}
		}
		else
		{
			// Decelerate to stop
			if (velocityX > 0)
			{
				velocityX -= deceleration * deltaTime;
				if (velocityX < 0) velocityX = 0;
			}
			else if (velocityX < 0)
			{
				velocityX += deceleration * deltaTime;
				if (velocityX > 0) velocityX = 0;
			}
		}

		// Apply horizontal movement
		offset_x = player_x + velocityX * deltaTime;

		// ========================================
		// PIXEL-PERFECT HORIZONTAL COLLISION
		// ========================================
		bool canMoveX = true;

		// Check multiple points along player's side
		for (int checkY = 0; checkY <= PlayerHeight; checkY += PlayerHeight / 4)
		{
			int row = (int)(player_y + checkY) / cell_size;
			int col;

			if (velocityX < 0)  // Moving left
			{
				col = (int)(offset_x) / cell_size;
			}
			else  // Moving right
			{
				col = (int)(offset_x + PlayerWidth) / cell_size;
			}

			if (row >= 0 && row < height && col >= 0 && col < width)
			{
				if (lvl[row][col] == '#')
				{
					canMoveX = false;
					
					// ✅ WALL BOUNCE & ROTATION
					if (col == 0 || col == width - 1)  // Hit side walls
					{
						velocityX = -velocityX * 0.5f;  // Bounce back with reduced speed
						rotationAngle += (velocityX > 0 ? 180 : -180);  // Spin!
					}
					else
					{
						velocityX = 0;  // Stop at regular blocks
					}
					break;
				}
			}
		}

		if (canMoveX)
		{
			player_x = offset_x;
		}

		// Keep player in bounds
		if (player_x < cell_size)
		{
			player_x = cell_size;
			velocityX = -velocityX * 0.3f;  // Bounce
			rotationAngle += 180;
		}
		if (player_x + PlayerWidth > screen_x - cell_size)
		{
			player_x = screen_x - cell_size - PlayerWidth;
			velocityX = -velocityX * 0.3f;  // Bounce
			rotationAngle -= 180;
		}

		// ========================================
		// JUMPING
		// ========================================
		if (Keyboard::isKeyPressed(Keyboard::Space) && onGround)
		{
			velocityY = jumpStrength;
			onGround = false;
		}

		// ========================================
		// SMOOTH GRAVITY & VERTICAL MOVEMENT
		// ========================================
		offset_y = player_y;

		if (!onGround)
		{
			velocityY += gravity * deltaTime;

			if (velocityY > terminal_Velocity)
			{
				velocityY = terminal_Velocity;
			}
		}

		offset_y += velocityY * deltaTime;

		// ========================================
		// PIXEL-PERFECT VERTICAL COLLISION
		// ========================================

		// CHECK DOWNWARD COLLISION (landing)
		if (velocityY >= 0)  // Falling or stationary
		{
			bool hitGround = false;

			for (int checkX = 0; checkX <= PlayerWidth; checkX += PlayerWidth / 4)
			{
				int bot_row = (int)(offset_y + PlayerHeight) / cell_size;
				int col = (int)(player_x + checkX) / cell_size;

				if (bot_row >= 0 && bot_row < height && col >= 0 && col < width)
				{
					if (lvl[bot_row][col] == '#')
					{
						// Snap to top of platform
						player_y = bot_row * cell_size - PlayerHeight;
						velocityY = 0;
						onGround = true;
						hitGround = true;
						rotationAngle = 0;  // Reset rotation when landing
						break;
					}
				}
			}

			if (!hitGround)
			{
				player_y = offset_y;
				onGround = false;
			}
		}
		else  // Moving upward
		{
			player_y = offset_y;
		}

		// CHECK UPWARD COLLISION (hitting ceiling)
		if (velocityY < 0)
		{
			bool hitCeiling = false;

			for (int checkX = 0; checkX <= PlayerWidth; checkX += PlayerWidth / 4)
			{
				int top_row = (int)(player_y) / cell_size;
				int col = (int)(player_x + checkX) / cell_size;

				if (top_row >= 0 && top_row < height && col >= 0 && col < width)
				{
					if (lvl[top_row][col] == '#')
					{
						velocityY = 0;
						player_y = (top_row + 1) * cell_size;
						hitCeiling = true;
						break;
					}
				}
			}
		}

		// Keep in vertical bounds
		if (player_y < 0)
		{
			player_y = 0;
			velocityY = 0;
		}
		if (player_y + PlayerHeight > screen_y)
		{
			player_y = screen_y - PlayerHeight;
			velocityY = 0;
			onGround = true;
		}

		// ========================================
		// SMOOTH ROTATION DECAY
		// ========================================
		if (rotationAngle != 0)
		{
			// Gradually return to 0 rotation
			if (rotationAngle > 0)
			{
				rotationAngle -= 360 * deltaTime;
				if (rotationAngle < 0) rotationAngle = 0;
			}
			else
			{
				rotationAngle += 360 * deltaTime;
				if (rotationAngle > 0) rotationAngle = 0;
			}
		}

		// ========================================
		// RENDERING
		// ========================================
		window.clear();

		display_level(window, lvl, bgTex, bgSprite, blockTexture, blockSprite, height, width, cell_size);

		// ✅ Draw player with rotation and facing direction
		PlayerSprite.setPosition(player_x + PlayerWidth/2, player_y + PlayerHeight/2);
		PlayerSprite.setRotation(rotationAngle);
		
		// Flip sprite based on facing direction
		if (facingRight)
		{
			PlayerSprite.setScale(abs(PlayerSprite.getScale().x), PlayerSprite.getScale().y);
		}
		else
		{
			PlayerSprite.setScale(-abs(PlayerSprite.getScale().x), PlayerSprite.getScale().y);
		}

		window.draw(PlayerSprite);

		// ✅ Debug hitbox (optional - comment out if not needed)
		RectangleShape hitbox(Vector2f(PlayerWidth, PlayerHeight));
		hitbox.setPosition(player_x, player_y);
		hitbox.setFillColor(Color(0, 255, 0, 50));  // Semi-transparent green
		hitbox.setOutlineColor(Color::Green);
		hitbox.setOutlineThickness(1);
		window.draw(hitbox);

		window.display();
	}

	// Cleanup
	lvlMusic.stop();
	for (int i = 0; i < height; i++)
	{
		delete[] lvl[i];
	}
	delete[] lvl;

	return 0;
}
