#include <stdio.h> // for standard printf (it is more thread safe than iostream and cout
#include <iostream>
#include <direct.h> // for current working directory
#include <string>

// for random number generator
#include <cstdlib>
#include <ctime>

//for fabs
#include <math.h>

// SDL
#include <SDL.h>
#include <SDL_ttf.h>





/* ~~~~~~~~~~~~~~~~~~ FOOD ~~~~~~~~~~~~~~~~~~ */
class Food
{
public:
	SDL_Rect rect_food;
	Uint32 food_timer; // [ms] = 0.001 [s] // max 5 sec
	bool food_poison = false;

	// create a food object
	Food(int cell_size, int total_cell_x, int total_cell_y)
	{
		rect_food.w = cell_size;
		rect_food.h = cell_size;
		rect_food.x = (rand() % total_cell_x) * cell_size;
		rect_food.y = (rand() % total_cell_y) * cell_size;
	}

	~Food()
	{
		printf("\n Food is destroyed");
	}

	void update_position(int& total_cell_x, int& total_cell_y)
	{
		food_timer = SDL_GetTicks();
		printf("\n Timer = %d", food_timer);

		food_poison = (bool)(rand() % 2);
		printf("\n Food_poison = %d", food_poison);
		rect_food.x = (rand() % total_cell_x) * rect_food.w; // cell_size
		rect_food.y = (rand() % total_cell_y) * rect_food.h; // cell_size
	}

	void update_render(SDL_Renderer* render)
	{
		// color of the rect_food
		if (food_poison)
			SDL_SetRenderDrawColor(render, 210, 230, 50, 255);
		else
			SDL_SetRenderDrawColor(render, 255, 0, 0, 255);
		
		SDL_RenderFillRect(render, &rect_food);
	}
};




// short: -32768 to 32767 (2 bytes); int = 4 bytes
// why it is better to use int instead of short: short can save some memory however, because short is not cover the full register, the code will perform slower 
// https://stackoverflow.com/questions/50558672/why-is-it-bad-to-use-short
/* ~~~~~~~~~~~~~~~~~~ SNAKE ~~~~~~~~~~~~~~~~~~ */
class Snake
{
public:
	int max_body_length; // 15
	int i_body_part;
	int current_body_length; // 3

	bool food_collision = false;
	bool snake_dead = false;
	int direction_x, direction_y; // direction: -1; 0; 1
	
	SDL_Rect rect_head;
	SDL_Rect* rect_body = NULL;
	SDL_Rect rect_body_part;


	// create a snake
	Snake(int cell_size, int total_cell_y, int max_body_length, int current_body_length)
	{
		// Snake head
		rect_head.w = cell_size;
		rect_head.h = cell_size;
		rect_head.x = 5 * cell_size;
		rect_head.y = (total_cell_y / 2) * cell_size;

		this->max_body_length = max_body_length;
		this->current_body_length = current_body_length;

		rect_body = new SDL_Rect[max_body_length];
		i_body_part = 0;

		rect_body_part.w = cell_size;
		rect_body_part.h = cell_size;
		rect_body_part.y = rect_head.y; // snake body is initially located horizontally
		for (i_body_part = 0; i_body_part < current_body_length; i_body_part++)
		{
			rect_body_part.x = rect_head.x - (current_body_length - i_body_part) * rect_body_part.w;
			rect_body[i_body_part] = rect_body_part;
		}
		i_body_part = current_body_length - 1;

		direction_x = 1;
		direction_y = 0;
	}

	// Free memory
	~Snake()
	{
		delete[] rect_body;
		rect_body = NULL;
		printf("\n Snake is destroyed");
	}


	void checkCollision_food(Food* food, int& total_cell_x, int& total_cell_y, int& total_points, int& max_level_points)
	{
		food_collision = false;

		// x positive direction // head.y + head.h >= food.y + 1 && head.y + 1 <= food.y + food.h // head.x + head.w > food.x
		if (rect_head.x + rect_head.w == food->rect_food.x + food->rect_food.w && rect_head.y == food->rect_food.y)
			food_collision = true;

		// y positive direction
		if (rect_head.y + rect_head.h == food->rect_food.y + food->rect_food.h && rect_head.x == food->rect_food.x)
			food_collision = true;

		// x or y negative direction
		if (rect_head.x == food->rect_food.x && rect_head.y == food->rect_food.y)
			food_collision = true;


		// if snake eats food
		if (food_collision)
		{
			total_points++;
			printf("\n Collision with food! Total points = %d", total_points);

			// remove one body part if food was poisoned
			if (food->food_poison)
			{
				update_body(false); // move on one cell
				current_body_length--;
				i_body_part--;
				printf("\n Current size %d", current_body_length);
				if (current_body_length <= 0)
				{
					current_body_length = 0;
					snake_dead = true;
					printf("\n Snake is dead (no body)!");
					return;
				}
			}
			else if (current_body_length < max_body_length) // add new body part if food was OK
			{
				current_body_length++;
				i_body_part++;
				if (direction_x != 0) // horizontal move
				{
					rect_body_part.x = rect_head.x - direction_x * rect_body_part.w; // cell_size
					rect_body_part.y = rect_head.y;
				}
				else // vertical move
				{
					rect_body_part.y = rect_head.y - direction_y * rect_body_part.h; // cell_size
					rect_body_part.x = rect_head.x;
				}
				rect_body[i_body_part] = rect_body_part;
				printf("\n Current size %d", current_body_length);
			}
			
			// create a new food after eating the previous one
			if (total_points < max_level_points) // if total_points > max_level_points => don't need to create food
			{
				food->update_position(total_cell_x, total_cell_y);
			}
		} // food collision
	}


	// check snake status: dead or alive
	void checkCollision(int& window_width, int& window_height)
	{
		// check collision with body
		for (int i = 0; i < current_body_length; i++)
		{
			if (rect_head.x == rect_body[i].x && rect_head.y == rect_body[i].y)
			{
				printf("\n Snake is dead (hit yourself)!");
				snake_dead = true;
				return;
			}

		}

		// check if snake hits the border
		if (rect_head.x == window_width || rect_head.x == 0)
		{
			snake_dead = true;
			printf("\n Snake is dead (hit the border)!");
			return;
		}
		if (rect_head.y == window_height || rect_head.y == 0)
		{
			snake_dead = true;
			printf("\n Snake is dead (hit the border)!");
			return;
		}
	}


	// update snake (from tail to head)
	void update_body(bool with_head)
	{
		if (current_body_length != 0)
		{
			// start from the tail (end of the body)
			for (int i = 0; i < current_body_length - 1; i++)
			{
				if (rect_body[i].x == rect_body[i + 1].x) // vertical move
					rect_body[i].y = rect_body[i + 1].y;

				if (rect_body[i].y == rect_body[i + 1].y) // horizontal move
					rect_body[i].x = rect_body[i + 1].x;
			}

			// last body part (before head)
			if (rect_body[current_body_length - 1].x == rect_head.x) // vertical move
				rect_body[current_body_length - 1].y = rect_head.y;

			if (rect_body[current_body_length - 1].y == rect_head.y) // horizontal move
				rect_body[current_body_length - 1].x = rect_head.x;
		}

		if (with_head)
		{
			rect_head.x = rect_head.x + direction_x * rect_head.w;
			rect_head.y = rect_head.y + direction_y * rect_head.h;
		}
	}


	void update_render(SDL_Renderer* render)
	{
		SDL_SetRenderDrawColor(render, 0, 0, 255, 255); // color of the rect_head
		SDL_RenderFillRect(render, &rect_head);
		SDL_SetRenderDrawColor(render, 0, 0, 0, 255); // color of the border of the rect_head
		SDL_RenderDrawRect(render, &rect_head);

		if (current_body_length != 0)
		{
			SDL_SetRenderDrawColor(render, 50, 170, 230, 255); // color of the rect_body
			SDL_RenderFillRects(render, rect_body, current_body_length);
			SDL_SetRenderDrawColor(render, 0, 0, 0, 255); // color of the border of the rect_body
			SDL_RenderDrawRects(render, rect_body, current_body_length);
		}
	}
};




/*
struct Sizes
{
	int window_width; // window width
	int window_height; // window height
	int cell_size; // 20 // size of your own "pixel"
	int total_cell_x; // total amount of your "pixels" in X-direction
	int total_cell_y; // total amount of your "pixels" in Y-direction
};
*/



/* ~~~~~~~~~~~~~~~~~~ GAME ~~~~~~~~~~~~~~~~~~ */
class Game
{
private:
	//Sizes game_size;
	int window_width; // window width
	int window_height; // window height
	int cell_size; // 20 // size of your own "pixel"
	int total_cell_x; // total amount of your "pixels" in X-direction
	int total_cell_y; // total amount of your "pixels" in Y-direction

	bool window_close = false;
	bool game_pause = false;
	bool error_status = false;

	SDL_Window* window = NULL;
	SDL_Renderer* render = NULL;
	Snake* snake = NULL;
	Food* food = NULL;

	SDL_Event any_event;
	int total_points;
	int max_level_points; // 20

	// for text
	SDL_Surface* text_surface = NULL;
	SDL_Texture* text_texture = NULL;
	TTF_Font* font = NULL;

	// for FPS
	Uint64 start_fps_timer = 0;
	Uint64 end_fps_timer = 0;
	float elapsed_seconds = 0.0f;
	float avgFPS = 0.0f;

public:
	
	// initialization
	Game(int window_width, int window_height, int cell_size) 
	{
		this->window_width = window_width;
		this->window_height = window_height;
		this->cell_size = cell_size;
		this->total_cell_x = window_width / cell_size;
		this->total_cell_y = window_height / cell_size;

		total_points = 0;
		max_level_points = 20;
		
		window = SDL_CreateWindow("Snake Game", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, window_width, window_height, SDL_WINDOW_SHOWN);
		if (window == NULL)
		{
			print_error("SDL_CreateWindow");
			error_status = true;
			return;
		}

		render = SDL_CreateRenderer(window, -1, 0);
		if (render == NULL)
		{
			print_error("SDL_CreateRenderer");
			error_status = true;
			return;
		}


		// SDL_GetBasePath() returns the directory of the EXECUTABLE file
		// load font: the location of the font should be the same as the SDL_ttf.dll. Otherwise, font.ttf should be located where the .exe is located
		std::string font_path(SDL_GetBasePath());
		font_path.append("KirangHaerang-Regular.ttf");
		font = TTF_OpenFont(font_path.c_str(), 24);
		if (font == NULL)
		{
			print_error("TTF_OpenFont");
			error_status = true;
			return;
		}

		// max_body_length = 15
		// current_body_length = 3
		snake = new Snake(cell_size, total_cell_y, 15, 3);

		food = new Food(cell_size, total_cell_x, total_cell_y);
	}

	// Free memory
	~Game()
	{
		// Destructor is called when a delete operator is called.
		delete food; food = NULL;
		delete snake; snake = NULL;

		TTF_CloseFont(font);

		if (text_texture != NULL)
			SDL_DestroyTexture(text_texture);
		SDL_FreeSurface(text_surface);
		text_texture = NULL;
		text_surface = NULL;

		SDL_DestroyRenderer(render); render = NULL;
		printf("\n Renderer is destroyed!");

		SDL_DestroyWindow(window); window = NULL;
		printf("\n Window is destroyed!");

		printf("\n Game is destroyed!");
	}


	void show_board_lines(SDL_Renderer* render, int& cell_size, int& Nx, int& Ny)
	{
		int x1, y1, x2, y2;
		SDL_SetRenderDrawColor(render, 255, 255, 255, 255); // white

		// horizontal lines
		for (int iy = 0; iy <= Ny; iy++)
		{
			y1 = iy * cell_size; // y2 == y1
			for (int ix = 0; ix <= Nx - 1; ix++)
			{
				x1 = ix * cell_size;
				x2 = (ix + 1) * cell_size;
				SDL_RenderDrawLine(render, x1, y1, x2, y1);
			}
		}

		// vertical lines
		for (int ix = 0; ix <= Nx; ix++)
		{
			x1 = ix * cell_size; // x1 == x2
			for (int iy = 0; iy <= Ny - 1; iy++)
			{
				y1 = iy * cell_size;
				y2 = (iy + 1) * cell_size;
				SDL_RenderDrawLine(render, x1, y1, x1, y2);
			}
		}
	}


	void check_event()
	{
		if (any_event.type == SDL_QUIT)
			window_close = true;

		if (any_event.type == SDL_KEYDOWN)
		{
			printf("\n pressed %d", any_event.key.keysym.sym);
			switch (any_event.key.keysym.sym)
			{
			case SDLK_ESCAPE:
				game_pause = true; // New window (or SDL_Rect): Do you want to quit the game? Yes (Y) No (N)
				break;
				
			case SDLK_y:
				if (game_pause)
					window_close = true;
				break;

			case SDLK_n:
				if (game_pause)
					game_pause = false;
				break;

			case SDLK_DOWN:
				if (snake->direction_x != 0)
				{
					snake->direction_y = 1;
					snake->direction_x = 0;
				}
				break;

			case SDLK_UP:
				if (snake->direction_x != 0)
				{
					snake->direction_y = -1;
					snake->direction_x = 0;
				}
				break;

			case SDLK_RIGHT:
				if (snake->direction_y != 0)
				{
					snake->direction_x = 1;
					snake->direction_y = 0;
				}
				break;

			case SDLK_LEFT:
				if (snake->direction_y != 0)
				{
					snake->direction_x = -1;
					snake->direction_y = 0;
				}
				break;
			}
		}
	}


	void pause_window(SDL_Renderer* render)
	{
		// text
		SDL_Color color = { 0, 0, 0, 255 };
		text_surface = TTF_RenderText_Solid(font, "Do you want to quit the game?", color);
		text_texture = SDL_CreateTextureFromSurface(render, text_surface);
		SDL_Rect rect_text, rect_pause;
		int text_w, text_h;
		SDL_QueryTexture(text_texture, NULL, NULL, &text_w, &text_h);

		rect_pause.w = text_w + 20; rect_pause.h = (text_h + 20) * 2;
		rect_pause.x = (window_width - rect_pause.w) / 2;
		rect_pause.y = (window_height - rect_pause.h) / 2;
		rect_text.w = text_w; rect_text.h = text_h;
		rect_text.x = rect_pause.x + 10;
		rect_text.y = rect_pause.y + 10;

		// a new small window
		SDL_SetRenderDrawColor(render, 255, 180, 100, 255);
		SDL_RenderFillRect(render, &rect_pause);
		SDL_SetRenderDrawColor(render, 255, 155, 50, 255);
		SDL_RenderDrawRect(render, &rect_pause);
		// copy question text 
		SDL_RenderCopy(render, text_texture, NULL, &rect_text);

		SDL_DestroyTexture(text_texture);
		SDL_FreeSurface(text_surface);
		text_texture = NULL;
		text_surface = NULL;

		text_surface = TTF_RenderText_Solid(font, "Yes (Y)", color);
		text_texture = SDL_CreateTextureFromSurface(render, text_surface);
		rect_text.w = text_surface->w; rect_text.h = text_h;
		rect_text.x = rect_pause.x + 10;
		rect_text.y = rect_pause.y + text_h + 30;
		// copy answer Yes
		SDL_RenderCopy(render, text_texture, NULL, &rect_text);

		SDL_DestroyTexture(text_texture);
		SDL_FreeSurface(text_surface);
		text_texture = NULL;
		text_surface = NULL;

		text_surface = TTF_RenderText_Solid(font, "No (N)", color);
		text_texture = SDL_CreateTextureFromSurface(render, text_surface);
		rect_text.w = text_surface->w; rect_text.h = text_h;
		rect_text.x = rect_pause.x + rect_pause.w - rect_text.w - 10;
		rect_text.y = rect_pause.y + text_h + 30;
		// copy answer No
		SDL_RenderCopy(render, text_texture, NULL, &rect_text);

		SDL_DestroyTexture(text_texture);
		SDL_FreeSurface(text_surface);
		text_texture = NULL;
		text_surface = NULL;

		SDL_Delay(200); // 1000 / 5 => 5 FPS
		//SDL_Delay(1000 / 30); // 33.3333 => 30 fps
		SDL_RenderPresent(render);
	}



	// MAIN GAME LOOP
	void play()
	{
		food->food_timer = SDL_GetTicks(); // initial value of timer (miliseconds = 0.001*seconds)

		while (!window_close && !snake->snake_dead) // !snake_dead && current_body_length > 0
		{
			start_fps_timer = SDL_GetPerformanceCounter(); // micro or nanoseconds

			// HANDLE EVENTS
			while (SDL_PollEvent(&any_event) != 0) // if there is any available event
			{
				check_event();
			}

			// Game is on pause
			if (game_pause)
			{
				// show pause window
				food->food_timer = SDL_GetTicks(); // to safe food at the same place
				pause_window(render);
			} 
			else
			{
				// UDATE THE WORLD
				SDL_SetRenderDrawColor(render, 160, 245, 60, 255); // color of the level background
				SDL_RenderClear(render);

				show_board_lines(render, cell_size, total_cell_x, total_cell_y); // lines

				// Update food position and check snake collision with food
				if (total_points < max_level_points)
				{
					// food can be on the screen no more than 5 sec
					if ((SDL_GetTicks() - food->food_timer) / 1000.0f >= 5.0f)
					{
						// Update food
						food->update_position(total_cell_x, total_cell_y);
					}

					snake->checkCollision_food(food, total_cell_x, total_cell_y, total_points, max_level_points);
				}


				// update snake position (from tail to head)
				snake->update_body(true);

				// check if snake hits the border or hits itself
				snake->checkCollision(window_width, window_height);

				// portal to the next level
				//if (total_points == max_level_points)
				//{
				//	SDL_SetRenderDrawColor(render, 0, 0, 0, 255);
				//	SDL_RenderFillRect(render, &rect_portal);
				//}

				// check if it goes to the next level
				//if (total_points == max_level_points && rect_head.x == window_width && rect_head.y >= rect_portal.y && rect_head.y <= rect_portal.y + rect_portal.h)
				//{
				//	printf("\n Go to the next level!");
				//	snake_dead = true;
				//}

				// RENDER THE WORLD
				if (total_points < max_level_points) // && !snake_dead
					food->update_render(render);

				snake->update_render(render);

				SDL_Delay(200); // 1000 / 5 = 200 => 5 FPS
				SDL_RenderPresent(render);
			} // no pause


			end_fps_timer = SDL_GetPerformanceCounter(); // micro or nanoseconds => to know it, use SDL_GetPerformanceFrequency
			elapsed_seconds = (end_fps_timer - start_fps_timer) / ((float)SDL_GetPerformanceFrequency()); // SDL_GetPerformanceFrequency = resolution of SDL_GetPerformanceCounter()
			if (elapsed_seconds > 0.0f)
				avgFPS = 1.0f / elapsed_seconds;
			else
				avgFPS = 0.0f;
			printf("\n Average fps = %.1f", avgFPS);

		} // while (!close or !snake_dead)
	}


	void print_error(const char* function_name)
	{
		printf("\n%s() is failed! %s \n", function_name, SDL_GetError());
	}


	bool get_error_status()
	{
		return error_status;
	}
};


void func(int* array, int n)
{
	for (int i = 0; i < n; i++)
		array[i] = array[i] * 10;
}



int main(int argc, char** argv)
{
	int* array = new int[5];
	printf("\n Original: ");
	for (int i = 0; i < 5; i++)
	{
		array[i] = i + 1;
		printf("%d; ", array[i]);
	}

	func(array, 5);
	printf("\n Updated: ");
	for (int i = 0; i < 5; i++)
		printf("%d; ", array[i]);
	delete[] array;
	//std::cin.get();

	srand((unsigned int)time(0)); // Get a different random number each time the program runs
	
	printf("Hello world! Now I'm planning to do Snake game with SDL2! \n");

	// initialize SDL
	if (SDL_Init(SDL_INIT_VIDEO) < 0) // SDL_INIT_EVERYTHING // SDL_INIT_VIDEO
	{
		printf("\n%s() is failed! %s \n", "SDL_Init", SDL_GetError());
		return -1;
	}

	if (TTF_Init() < 0)
	{
		printf("\n%s() is failed! %s \n", "TTF_Init", SDL_GetError());
		return -1;
	}


	// create a game window
	int window_width = 640; // Game class
	int window_height = 480; // Game class
	int cell_size = 20; // square // Game class

	// Create Game
	Game* game = new Game(window_width, window_height, cell_size);

	if (game->get_error_status()) // error_status == true
	{
		printf("\n Failed in creating a new game! \n");
		delete game;
		game = NULL;
		return -1;
	}

	/*
	SDL_Rect rect_portal; // Level class ? function
	rect_portal.w = cell_size; // Level class ? function
	rect_portal.h = 2 * cell_size; // Level class ? function
	rect_portal.x = window_width - cell_size; // Level class ? function
	rect_portal.y = (rand() % (total_cell_y - 1)) * cell_size; // Level class ? function
	printf("\n portal.x = %d; portal.y = %d", rect_portal.x, rect_portal.y);
	*/
	
	// main game loop
	game->play();


	// Free memory
	delete game;

	// Quit SDL
	TTF_Quit();
	SDL_Quit();

	printf("\nAfter quitting SDL\n");
	std::cin.get();

	return 0;
}


