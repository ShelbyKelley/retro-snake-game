#include <deque>
#include <iostream>
#include <raylib.h>
#include <raymath.h>

using namespace std;

Color green = {173, 204, 96, 255};
Color darkGreen = {43, 51, 24, 255};

const int cellSize = 30;
const int cellCount = 25;
const int offset = 75;

double lastUpdateTime = 0;

bool ElementInDeque(Vector2 element, deque<Vector2> deque) {
	for (int i = 0; i < deque.size(); i++) {
		if (Vector2Equals(deque[i], element)) {
			return true;
		}
	}
	return false;
}

bool EventTriggered(double interval) {
	double currentTime = GetTime();
	if (currentTime - lastUpdateTime >= interval) {
		lastUpdateTime = currentTime;
		return true;
	}
	return false;
}

class Snake {
public:
	deque<Vector2> startingPos = { Vector2{6, 9}, Vector2{5, 9}, Vector2{4, 9} };
	deque<Vector2> body = startingPos;

	Vector2 startingDir = {1, 0};
	Vector2 direction = startingDir;

	bool addSegment = false;

	void Draw() {
		for (int i = 0; i < body.size(); i++) {
			float x = body[i].x;
			float y = body[i].y;
			Rectangle rec = Rectangle{ offset + x * cellSize, offset + y * cellSize, cellSize, cellSize };
			DrawRectangleRounded(rec, 0.5, 6, darkGreen);
		}
	}

	void Update() {
		body.push_front(Vector2Add(body[0], direction));

		if (addSegment) {
			addSegment = false;
		}
		else {
			body.pop_back();
		}
	}

	void Reset() {
		body = startingPos;
		direction = startingDir;
	}
};

class Food {
public:
	Vector2 position;
	Texture2D texture;

	Food(deque<Vector2> snakeBody) {
		Image image = LoadImage("Graphics/food.png");
		texture = LoadTextureFromImage(image);
		UnloadImage(image);
		position = GenerateRandomPos(snakeBody);
	}

	~Food() {
		UnloadTexture(texture);
	}

	void Draw() {
		DrawTexture(texture, offset + position.x * cellSize, offset + position.y * cellSize, WHITE);
	}

	Vector2 GenerateRandomCell() {
		float x = GetRandomValue(0, cellCount - 1);
		float y = GetRandomValue(0, cellCount - 1);
		return {x, y};
	}

	Vector2 GenerateRandomPos(deque<Vector2> snakeBody) {
		Vector2 position = GenerateRandomCell();
		while (ElementInDeque(position, snakeBody)) {
			position = GenerateRandomCell();
		}
		return position;
	}
};

class Game {
public:
	Snake snake = Snake();
	Food food = Food(snake.body);

	bool running = true;
	int score = 0;

	Sound eatSound;
	Sound wallSound;

	Game() {
		InitAudioDevice();
		eatSound = LoadSound("Sounds/eat.mp3");
		wallSound = LoadSound("Sounds/wall.mp3");
	}

	~Game() {
		UnloadSound(eatSound);
		UnloadSound(wallSound);
		CloseAudioDevice();
	}

	void Draw() {
		food.Draw();
		snake.Draw();
	}

	void Update() {
		if (running) {
			snake.Update();
			CheckCollisionWithFood();
			CheckCollisionWithEdges();
			CheckCollisionWithTail();
		}
	}

	void CheckCollisionWithFood() {
		if (Vector2Equals(snake.body[0], food.position)) {
			food.position = food.GenerateRandomPos(snake.body);
			snake.addSegment = true;
			score++;
			PlaySound(eatSound);
		}
	}

	void CheckCollisionWithEdges() {
		if (snake.body[0].x == cellCount || snake.body[0].x == -1) {
			GameOver();
		}
		if (snake.body[0].y == cellCount || snake.body[0].y == -1) {
			GameOver();
		}
	}

	void CheckCollisionWithTail() {
		deque<Vector2> headlessBody = snake.body;
		headlessBody.pop_front();
		if (ElementInDeque(snake.body[0], headlessBody)) {
			GameOver();
		}
	}

	void GameOver() {
		snake.Reset();
		food.position = food.GenerateRandomPos(snake.body);
		running = false;
		score = 0;
		PlaySound(wallSound);
	}
};

int main()
{
	const int size = 2 * offset + cellSize * cellCount;
	InitWindow(size, size, "Retro Snake");
	SetTargetFPS(60);

	Game game = Game();

	while (WindowShouldClose() == false) {
		BeginDrawing();

		if (EventTriggered(0.2)) {
			game.Update();
		}

		if (IsKeyPressed(KEY_UP) && game.snake.direction.y != 1) {
			game.snake.direction = {0, -1};
			game.running = true;
		}
		if (IsKeyPressed(KEY_DOWN) && game.snake.direction.y != -1) {
			game.snake.direction = {0, 1};
			game.running = true;
		}
		if (IsKeyPressed(KEY_LEFT) && game.snake.direction.x != 1) {
			game.snake.direction = {-1, 0};
			game.running = true;
		}
		if (IsKeyPressed(KEY_RIGHT) && game.snake.direction.x != -1) {
			game.snake.direction = {1, 0};
			game.running = true;
		}

		// Draw
		ClearBackground(green);

		float rectPos = offset - 5;
		float rectDia = cellSize * cellCount + 10;
		DrawRectangleLinesEx(Rectangle{rectPos, rectPos, rectDia, rectDia}, 5, darkGreen);

		DrawText("Retro Snake", rectPos, 20, 40, darkGreen);

		float scoreX = cellSize * cellCount - 100;
		DrawText(TextFormat("Score: %i", game.score), scoreX, 20, 40, darkGreen);
		
		game.Draw();

		EndDrawing();
	}

	CloseWindow();
	return 0;
}
