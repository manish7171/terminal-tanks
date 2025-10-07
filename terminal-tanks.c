#include <inttypes.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <unistd.h> // Add this with other includes

#define _GNU_SOURCE
#define WORLD_HEIGHT 25
#define WORLD_WIDTH 80

#define GRAVITY 9.8
#define TIME_STEP 0.1

char display[WORLD_HEIGHT][WORLD_WIDTH + 1];
char world[WORLD_HEIGHT][WORLD_WIDTH];

typedef struct {
  double x, y;
  double vel_x, vel_y;
  int active;
} Projectile;

typedef struct {
  int x, y;
  int health;
  int player_id;
} Tank;

Tank tanks[2];
Projectile projectile;

int get_ground_level(int x) {
  if (x < 0 || x > WORLD_WIDTH) {
    return WORLD_HEIGHT - 1;
  }

  for (int y = 0; y < WORLD_HEIGHT; ++y) {
    if (world[y][x] == '*') {
      return y - 1;
    }
  }

  return WORLD_HEIGHT - 1;
}

void init_world() {
  // Clear world
  for (int y = 0; y < WORLD_HEIGHT; y++) {
    for (int x = 0; x < WORLD_WIDTH; x++) {
      world[y][x] = ' ';
    }
  }

  // Create simple terrain (sine wave)
  for (int x = 0; x < WORLD_WIDTH; x++) {
    int terrain_height = (int)(8 + 4 * sin(x * 0.1)) + WORLD_HEIGHT / 2;
    if (terrain_height >= WORLD_HEIGHT)
      terrain_height = WORLD_HEIGHT - 1;

    for (int y = terrain_height; y < WORLD_HEIGHT; y++) {
      world[y][x] = '*';
    }
  }
}

void init_tanks() {
  // left tank
  tanks[0].x = 10;
  tanks[0].y = get_ground_level(10);
  tanks[0].health = 100;
  tanks[0].player_id = 1;
  // right tank
  tanks[1].x = WORLD_WIDTH - 10;
  tanks[1].y = get_ground_level(WORLD_WIDTH - 10);
  tanks[1].health = 100;
  tanks[1].player_id = 2;

  projectile.active = 0;
}

void draw_world() {
  // Clear screen (simple way)
  system("clear");

  // Copy world to display buffer
  // char display[WORLD_HEIGHT][WORLD_WIDTH + 1];
  for (int y = 0; y < WORLD_HEIGHT; y++) {
    for (int x = 0; x < WORLD_WIDTH; x++) {
      display[y][x] = world[y][x];
    }
    display[y][WORLD_WIDTH] = '\0';
  }

  // Draw tanks
  display[tanks[0].y][tanks[0].x] = '1';
  display[tanks[1].y][tanks[1].x] = '2';

  // Draw projectile if active
  if (projectile.active) {
    int px = (int)projectile.x;
    int py = (int)projectile.y;

    if ((px > 0 && px <= WORLD_WIDTH) && (py > 0 && py <= WORLD_HEIGHT)) {
      display[py][px] = '#';
    }
  }
  // Print world
  for (int y = 0; y < WORLD_HEIGHT; y++) {
    printf("%s\n", display[y]);
  }

  // status
  printf("\nTank 1 Health: %d | Tank2 Health: %d \n", tanks[0].health,
         tanks[1].health);

  if (projectile.active) {
    printf("Projectile: (%.1f, %.1f)\n", projectile.x, projectile.y);
  }
}

int check_game_over() {
  if (tanks[0].health <= 0) {
    printf("\n ===Player 2 wins===\n");
    return 1;
  }

  if (tanks[1].health <= 0) {
    printf("\n ===Player 1 wins===\n");
    return 1;
  }
  return 0;
}

void fire_projectile(int tank_id, double angle, double power) {
  Tank *tank = &tanks[tank_id];

  double angle_rad = angle * M_PI / 180;

  projectile.x = tank->x;
  projectile.y = tank->y;

  projectile.vel_x = power * cos(angle_rad);
  projectile.vel_y = -power * sin(angle_rad);

  projectile.active = 1;
}

int update_projectile() {
  if (!projectile.active)
    return 0;

  // Update position
  projectile.x += projectile.vel_x * TIME_STEP;
  projectile.y += projectile.vel_y * TIME_STEP;

  // Update velocity (gravity)
  projectile.vel_y += GRAVITY * TIME_STEP;

  int px = (int)projectile.x;
  int py = (int)projectile.y;

  // Check bounds
  if (px < 0 || px >= WORLD_WIDTH || py >= WORLD_HEIGHT) {
    projectile.active = 0;
    return 1; // Shot ended
  }

  // Check collision with terrain
  if (py >= 0 && world[py][px] == '*') {
    // Destroy terrain in small radius
    for (int dy = -2; dy <= 2; dy++) {
      for (int dx = -2; dx <= 2; dx++) {
        int tx = px + dx;
        int ty = py + dy;
        if (tx >= 0 && tx < WORLD_WIDTH && ty >= 0 && ty < WORLD_HEIGHT) {
          if (dx * dx + dy * dy <= 4) { // Circle with radius 2
            world[ty][tx] = ' ';
          }
        }
      }
    }

    // Check if tanks were hit
    for (int i = 0; i < 2; i++) {
      int dist_x = tanks[i].x - px;
      int dist_y = tanks[i].y - py;
      if (dist_x * dist_x + dist_y * dist_y <= 9) { // Within damage radius
        tanks[i].health -= 25;
        if (tanks[i].health < 0)
          tanks[i].health = 0;
        printf("\nTank %d hit! Health: %d\n", i + 1, tanks[i].health);
      }
    }

    projectile.active = 0;
    return 1; // Shot ended
  }

  return 0; // Still flying
}

void move_tank(int tank_id, int direction) {
    Tank* tank = &tanks[tank_id];
    int new_x = tank->x + direction;
    
    // Check bounds
    if (new_x < 0 || new_x >= WORLD_WIDTH) {
        printf("Can't move off the edge!\n");
        return;
    }
    
    // Check if other tank is there
    int other_tank = 1 - tank_id;
    if (new_x == tanks[other_tank].x) {
        printf("Can't move into other tank!\n");
        return;
    }
    
    // Move tank
    tank->x = new_x;
    
    // Update y position to stay on ground
    tank->y = get_ground_level(tank->x);
}
int main() {
  init_world();
  init_tanks();

  int game_running = 1;
  int current_player = 0;

  printf("====GAME CONSOLE===\n");
  printf("Press any key to continue...");

  // game loop
   while (game_running) {
    draw_world();
    if (check_game_over()) {
      break;
    }

    printf("Player %d turn", current_player + 1);
    printf("Your tank is at position (%d,%d) \n", tanks[current_player].x,
           tanks[current_player].y);
// Movement phase
        printf("\nMovement: Enter 'a' (left), 'd' (right), or 's' (skip): ");
        char move_choice;
        scanf(" %c", &move_choice);  // Space before %c to skip whitespace
        
        if (move_choice == 'a') {
            move_tank(current_player, -1);  // Move left
            draw_world();
        } else if (move_choice == 'd') {
            move_tank(current_player, 1);   // Move right
            draw_world();
        }
    // get angle and power from user
    double power, angle;

    printf("Enter firing angle(0-180 degree): ");

    if (scanf("%lf", &angle) != 1) {
      printf("Invalid input!\n");
      while (getchar() != '\n')
        ; // Clear input buffer
      continue;
    }

    printf("Enter power (1-50): ");

    if (scanf("%lf", &power) != 1) {
      printf("Invalid input! \n");
      while (getchar() != '\n')
        ;
      continue;
    }

    if (angle < 0 || angle > 180 || power < 0 || power > 50) {
      printf("Invalid input");
      continue;
    }

    fire_projectile(current_player, angle, power);
    // Animate projectile
    while (projectile.active) {
      draw_world();
      usleep(100000); // 0.1 second delay
      update_projectile();
    }

    // Final draw to show impact
    draw_world();

    printf("\nPress Enter to continue...\n");
    while (getchar() != '\n')
      ;        // Clear any remaining input
    getchar(); // Wait for Enter

    // Switch players
    current_player = 1 - current_player;
  }
  printf("Thanks for playing!\n");
  return 0;
}
