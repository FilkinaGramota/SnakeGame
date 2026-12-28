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


void print_error(const char* function_name)
{
	printf("\n%s() is failed! %s \n", function_name, SDL_GetError());
}

void show_board_lines(SDL_Renderer* render, int& cell_size, int& Nx, int& Ny);

//void message_box_hit_border();

bool checkCollision(SDL_Rect& head, SDL_Rect& food);
bool checkCollision(SDL_Rect& head, SDL_Rect* body, int& current_body_length);

void update_body(SDL_Rect& head, SDL_Rect* rect_body, int& current_body_length);






int main(int argc, char** argv)
{
	srand((unsigned int)time(0)); // Get a different random number each time the program runs
	
	printf("Hello world! Now I'm planning to do Snake game with SDL2! \n");

	// initialize SDL
	if (SDL_Init(SDL_INIT_VIDEO) < 0) // SDL_INIT_EVERYTHING // SDL_INIT_VIDEO
	{
		print_error("SDL_Init");
		return -1;
	}

	if (TTF_Init() < 0)
	{
		print_error("TTF_Init");
		return -1;
	}

	// create a window
	int window_width = 640;
	int window_height = 480;
	SDL_Window* window = SDL_CreateWindow("Snake Game", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, window_width, window_height, SDL_WINDOW_SHOWN);
	if (window == NULL)
	{
		print_error("SDL_CreateWindow");
		return -1;
	}

	// Create/get a window surface to draw on it
	/*
	SDL_Surface* window_surface = SDL_GetWindowSurface(window);
	if (window_surface == NULL)
	{
		print_error("SDL_GetWindowSurface");
		return -1;
	}

	// Fill the surface with the color
	SDL_FillRect(window_surface, NULL, SDL_MapRGB(window_surface->format, 160, 245, 60));

	// Update the window surface changes
	SDL_UpdateWindowSurface(window);
	*/

	// create a renderer
	SDL_Renderer* render = SDL_CreateRenderer(window, -1, 0);
	//SDL_SetRenderDrawColor(render, 160, 245, 60, 1); // color of the window
	//SDL_RenderClear(render);

	// create a rectangle (prototype of a snake)

	int cell_size = 20; // square
	int total_cell_x = window_width / cell_size;
	int total_cell_y = window_height / cell_size;


	SDL_Rect rect_head;
	rect_head.w = cell_size;
	rect_head.h = cell_size;
	rect_head.x = 5 * cell_size;
	rect_head.y = (total_cell_y / 2) * cell_size;
	//SDL_SetRenderDrawColor(render, 0, 0, 255, 1); // color of the rectangle
	//SDL_RenderDrawRect(render, &rect);

	int max_body_length = 15;
	SDL_Rect* rect_body = new SDL_Rect[max_body_length];
	SDL_Rect rect_body_part;
	int i_body_part = 0, current_body_length = 3;
	// 0
	rect_body_part.w = cell_size;
	rect_body_part.h = cell_size;
	rect_body_part.x = rect_head.x - (current_body_length - i_body_part) * rect_body_part.w;
	rect_body_part.y = rect_head.y;
	rect_body[i_body_part] = rect_body_part;
	
	// 1
	i_body_part++;
	rect_body_part.x = rect_head.x - (current_body_length - i_body_part) * rect_body_part.w;
	rect_body_part.y = rect_head.y;
	rect_body[i_body_part] = rect_body_part;

	// 2
	i_body_part++;
	rect_body_part.x = rect_head.x - (current_body_length - i_body_part) * rect_body_part.w;
	rect_body_part.y = rect_head.y;
	rect_body[i_body_part] = rect_body_part;


	SDL_Rect rect_food;
	rect_food.w = cell_size;
	rect_food.h = cell_size;
	rect_food.x = (rand() % total_cell_x) * cell_size; // rand() % (window_width - rect_food.w - 1) + 1;
	rect_food.y = (rand() % total_cell_y) * cell_size; // rand() % (window_height - rect_food.h - 1) + 1;
	bool food_poison = false;
	printf("\n food.x = %d; food.y = %d", rect_food.x, rect_food.y);


	SDL_Rect rect_portal;
	rect_portal.w = cell_size;
	rect_portal.h = 2 * cell_size;
	rect_portal.x = window_width - cell_size;
	rect_portal.y = (rand() % (total_cell_y - 1)) * cell_size;
	printf("\n portal.x = %d; portal.y = %d", rect_portal.x, rect_portal.y);

	
	
	// keep window open until we press the button "Close"
	bool window_close = false;
	bool game_pause = false;
	bool collision = false;
	bool snake_dead = false;
	int total_points = current_body_length;
	int max_level_points = 20;
	int direction_x = 1, direction_y = 0; // direction: -1; 0; 1
	Uint32 start_timer = SDL_GetTicks(); // initial value of timer (miliseconds = 0.001*seconds)

	SDL_Event any_event;
	Uint64 start_fps_timer = 0;
	Uint64 end_fps_timer = 0;
	float elapsed_seconds = 0.0f;
	float avgFPS = 0.0f;
	//float speed = 0.005;
	//float image_x = rect_head.x + direction_x*speed, image_y = rect_head.y + direction_y*speed;

	// for text
	SDL_Surface* text_surface = NULL;
	SDL_Texture* text_texture = NULL;
	// load font: the location of the font should be the same as the SDL_ttf.dll. Otherwise, font.ttf should be located where the .exe is located
	TTF_Font* font = NULL;
	char buffer[1024]; 
	if (_getcwd(buffer, 1024) != NULL) // you can also try SDL_GetBasePath() to get the directory of the EXECUTABLE file
	{
		//std::string font_path(buffer);
		//std::string font_path("fonts\\KirangHaerang\\KirangHaerang-Regular.ttf");
		std::string font_path(SDL_GetBasePath());
		font_path.append("KirangHaerang-Regular.ttf");
		font = TTF_OpenFont(font_path.c_str(), 24);
		if (font == NULL)
		{
			window_close = true;
			print_error("TTF_OpenFont");
		}
	}
	else
	{
		window_close = true;
		printf("\n Error getting the game source directory");
	}


	

	// MAIN GAME LOOP
	while (!window_close && !snake_dead && current_body_length > 0)
	{
		start_fps_timer = SDL_GetPerformanceCounter(); // micro or nanoseconds

		while (SDL_PollEvent(&any_event))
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

				case SDLK_DOWN:
					if (direction_x != 0)
					{
						direction_y = 1;
						direction_x = 0;
					}
					break;

				case SDLK_UP:
					if (direction_x != 0)
					{
						direction_y = -1;
						direction_x = 0;
					}
					break;

				case SDLK_RIGHT:
					if (direction_y != 0)
					{
						direction_x = 1;
						direction_y = 0;
					}
					break;

				case SDLK_LEFT:
					if (direction_y != 0)
					{
						direction_x = -1;
						direction_y = 0;
					}
					break;
				}
			}
		} // while (event)

		
		if (game_pause)
		{
			start_timer = SDL_GetTicks(); // to safe food at the same place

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
			
			SDL_Delay(1000 / 30); // 33.3333 => 30 fps
			SDL_RenderPresent(render);

			SDL_WaitEvent(&any_event);
			if (any_event.type == SDL_KEYDOWN)
			{
				if (any_event.key.keysym.sym == SDLK_y)
					window_close = true;
				if (any_event.key.keysym.sym == SDLK_n)
					game_pause = false;
			}

		} // if game is paused
		else // no pause
		{
			SDL_SetRenderDrawColor(render, 160, 245, 60, 255); // color of the window
			SDL_RenderClear(render);

			show_board_lines(render, cell_size, total_cell_x, total_cell_y);
			
			
			// food can be on the screen no more than 5 sec
			if ((SDL_GetTicks() - start_timer) / 1000.0f >= 5.0f && total_points < max_level_points)
			{
				start_timer = SDL_GetTicks();
				printf("\n Timer = %d", start_timer);
				food_poison = (bool)(rand() % 2);
				printf("\n Food_poison = %d", food_poison);
				rect_food.x = (rand() % total_cell_x) * cell_size;
				rect_food.y = (rand() % total_cell_y) * cell_size;
			}


			collision = false;
			if (total_points < max_level_points)
				collision = checkCollision(rect_head, rect_food);

			if (collision)
			{
				start_timer = SDL_GetTicks();
				total_points++;
				printf("\n Collision with food! Total points = %d", total_points);
				// add new body part if food was OK
				/**/
				if (!food_poison && current_body_length < max_body_length)
				{
					current_body_length++;
					i_body_part++;
					if (direction_x != 0) // horizontal move
					{
						rect_body_part.x = rect_head.x - direction_x * cell_size;
						rect_body_part.y = rect_head.y;
					}
					else // vertical move
					{
						rect_body_part.y = rect_head.y - direction_y * cell_size;
						rect_body_part.x = rect_head.x;
					}
					rect_body[i_body_part] = rect_body_part;
					printf("\n Current size %d", current_body_length);
				}
				/**/

				// remove one body part if food was poisoned
				/**/
				if (food_poison)
				{
					update_body(rect_head, rect_body, current_body_length); // move on one cell
					current_body_length--;
					i_body_part--;
					printf("\n Current size %d", current_body_length);
					if (current_body_length <= 0)
					{
						current_body_length = 0;
						snake_dead = true;
						printf("\n Snake is dead (no body)!");
						//break; // break while loop
					}
				}
				/**/

				if (total_points < max_level_points) // if total_points > max_level_points => don't need to create food
				{
					food_poison = (bool)(rand() % 2);
					printf("\n Food_poison = %d", food_poison);
					rect_food.x = (rand() % total_cell_x) * cell_size; // rand() % (window_width - rect_food.w - 1) + 1;
					rect_food.y = (rand() % total_cell_y) * cell_size; // rand() % (window_height - rect_food.h - 1) + 1;
				}
			}




			// portal to the next level
			if (total_points == max_level_points)
			{
				SDL_SetRenderDrawColor(render, 0, 0, 0, 255);
				SDL_RenderFillRect(render, &rect_portal);
			}


			// update snake (from tail to head)
			if (current_body_length != 0)
				update_body(rect_head, rect_body, current_body_length);
			rect_head.x = rect_head.x + direction_x * cell_size; //image_x = image_x + direction_x*speed;
			rect_head.y = rect_head.y + direction_y * cell_size; //image_y = image_y + direction_y*speed;

			// check if it hits the border
			if (rect_head.x == window_width || rect_head.x == 0)
			{
				snake_dead = true;
				printf("\n Snake is dead (hit the border)!");
			}
			if (rect_head.y == window_height || rect_head.y == 0)
			{
				snake_dead = true;
				printf("\n Snake is dead (hit the border)!");
			}

			// check if it goes to the next level
			if (total_points == max_level_points && rect_head.x == window_width && rect_head.y >= rect_portal.y && rect_head.y <= rect_portal.y + rect_portal.h)
			{
				printf("\n Go to the next level!");
				snake_dead = true;
			}

			// check if it hits itself
			if (current_body_length != 0 && !snake_dead)
				snake_dead = checkCollision(rect_head, rect_body, current_body_length);

			if (total_points < max_level_points && !snake_dead)
			{
				SDL_SetRenderDrawColor(render, 255, 0, 0, 255); // color of the rect_food
				if (food_poison)
					SDL_SetRenderDrawColor(render, 210, 230, 50, 255);
				SDL_RenderFillRect(render, &rect_food);
			}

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

			SDL_Delay(200);
			SDL_RenderPresent(render);

		} // if no pause
		
		
		end_fps_timer = SDL_GetPerformanceCounter(); // micro or nanoseconds => to know it, use SDL_GetPerformanceFrequency
		elapsed_seconds = (end_fps_timer - start_fps_timer) / ((float)SDL_GetPerformanceFrequency()); // SDL_GetPerformanceFrequency = resolution of SDL_GetPerformanceCounter()
		if (elapsed_seconds > 0.0f)
			avgFPS = 1.0f / elapsed_seconds;
		else
			avgFPS = 0.0f;
		printf("\n Average fps = %.1f", avgFPS);

	} // main game loop 

	
	/*
	printf("\n Current source file = %s", __FILE__);
	char buffer[1024]; _getcwd(buffer, 1024);
	printf("\n Current working dir = %s", buffer);
	*/

	// Free memory
	delete[] rect_body;
	rect_body = NULL;

	TTF_CloseFont(font);

	if (text_texture != NULL)
		SDL_DestroyTexture(text_texture);
	SDL_FreeSurface(text_surface);
	text_texture = NULL;
	text_surface = NULL;

	SDL_DestroyRenderer(render);
	render = NULL;
	//SDL_DestroyWindowSurface(window);
	//window_surface = NULL;
	SDL_DestroyWindow(window);
	window = NULL;

	// Quit SDL
	TTF_Quit();
	SDL_Quit();



	printf("\nAfter quitting SDL\n");
	std::cin.get();

	return 0;
}



// show lines
void show_board_lines(SDL_Renderer* render, int& cell_size, int& Nx, int& Ny)
{
	int x1, y1, x2, y2;
	SDL_SetRenderDrawColor(render, 255, 255, 255, 255);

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





bool checkCollision(SDL_Rect& head, SDL_Rect& food)
{
	// x positive direction // head.y + head.h >= food.y + 1 && head.y + 1 <= food.y + food.h // head.x + head.w > food.x
	if (head.x + head.w == food.x + food.w && head.y == food.y)
		return true;

	// x negative direction
	if (head.x == food.x && head.y== food.y)
		return true;
	
	// y positive direction
	if (head.y + head.h == food.y + food.h && head.x == food.x)
		return true;

	// y negative direction
	if (head.y == food.y && head.x == food.x)
		return true;
		
	return false;
}


bool checkCollision(SDL_Rect& head, SDL_Rect* body, int& current_body_length)
{
	for (int i = 0; i < current_body_length; i++)
	{
		if (head.x == body[i].x && head.y == body[i].y)
		{
			printf("\n Snake is dead (hit yourself)!");
			return true;
		}
			
	}
	return false;
}


void update_body(SDL_Rect& head, SDL_Rect* rect_body, int& current_body_length)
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
	if (rect_body[current_body_length - 1].x == head.x) // vertical move
		rect_body[current_body_length - 1].y = head.y;
	
	if (rect_body[current_body_length - 1].y == head.y) // horizontal move
		rect_body[current_body_length - 1].x = head.x;
}

