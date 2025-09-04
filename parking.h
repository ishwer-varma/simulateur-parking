#include <stdlib.h>
#include <stdio.h>

void open_barrier(int barrier_id);
void close_barrier(int barrier_id);
int is_barrier_open(int barrier_id);
int is_parking_full();
int get_available_spaces();
int get_total_spaces();
int park_vehicle(int vehicle_id);
int remove_vehicle(int vehicle_id);
int is_vehicle_parked(int vehicle_id);

int take_ticket(int vehicle_id);
int pay_for_parking(int vehicle_id, float amount);
int total_amount_due(int vehicle_id);