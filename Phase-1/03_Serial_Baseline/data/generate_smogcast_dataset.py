import csv
import json
import math
import random
import os


# ==========================================
# SmogCast Dataset Configuration
# ==========================================

grid_rows = 64
grid_columns = 64
total_hours = 48
random_seed = 42

dataset_folder = "SmogCast_Dataset"

random.seed(random_seed)
os.makedirs(dataset_folder, exist_ok=True)


# ==========================================
# Calculate Pollution Hotspot Influence
# ==========================================

def calculate_hotspot_influence(row, column, center_row, center_column, spread):

    distance = (
        (row - center_row) ** 2 +
        (column - center_column) ** 2
    )

    influence = math.exp(
        -distance / (2 * spread ** 2)
    )

    return influence


# ==========================================
# Generate Initial PM2.5 Concentrations
# ==========================================

initial_conditions_path = os.path.join(
    dataset_folder, "initial_conditions.csv"
)

# Define synthetic pollution hotspot locations
pollution_hotspots = [
    (15, 18, 90, 7),
    (45, 20, 75, 9),
    (30, 48, 110, 8),
    (52, 50, 65, 6)
]

initial_pollution_grid = []

with open(initial_conditions_path, "w", newline="") as file:

    csv_writer = csv.writer(file)

    csv_writer.writerow([
        "row",
        "col",
        "pm25_ug_m3"
    ])

    for row in range(grid_rows):

        current_row = []

        for column in range(grid_columns):

            # Start with background pollution
            pm25_concentration = 35.0

            # Add natural spatial variation
            pm25_concentration += 8 * math.sin(row / 10)
            pm25_concentration += 6 * math.cos(column / 12)

            # Add influence from each pollution hotspot
            for hotspot_row, hotspot_column, intensity, spread in pollution_hotspots:

                hotspot_effect = calculate_hotspot_influence(
                    row,
                    column,
                    hotspot_row,
                    hotspot_column,
                    spread
                )

                pm25_concentration += intensity * hotspot_effect

            # Add a small random variation
            pm25_concentration += random.uniform(-2, 2)

            # Prevent negative or invalid concentration values
            pm25_concentration = max(5.0, pm25_concentration)

            current_row.append(pm25_concentration)

            csv_writer.writerow([
                row,
                column,
                round(pm25_concentration, 3)
            ])

        initial_pollution_grid.append(current_row)


# ==========================================
# Generate Hourly Environmental Data
# ==========================================

hourly_forcing_path = os.path.join(
    dataset_folder, "hourly_forcing.csv"
)

with open(hourly_forcing_path, "w", newline="") as file:

    csv_writer = csv.writer(file)

    csv_writer.writerow([
        "hour",
        "row",
        "col",
        "emission_ug_m3_h",
        "wind_u_m_s",
        "wind_v_m_s",
        "temperature_c",
        "relative_humidity_pct"
    ])

    for hour in range(total_hours):

        # Calculate daily temperature variation
        temperature = (
            27
            + 7 * math.sin(
                2 * math.pi * (hour - 8) / 24
            )
        )

        # Calculate corresponding humidity variation
        humidity = (
            60
            - 15 * math.sin(
                2 * math.pi * (hour - 8) / 24
            )
        )

        # Higher traffic activity during morning and evening
        traffic_activity = (
            0.5
            + 0.8 * math.exp(
                -((hour - 8) ** 2) / 12
            )
            + 0.9 * math.exp(
                -((hour - 18) ** 2) / 15
            )
        )

        for row in range(grid_rows):

            for column in range(grid_columns):

                # Calculate pollution emissions
                emission_rate = 2.0

                emission_rate += 8 * calculate_hotspot_influence(
                    row, column, 15, 18, 8
                )

                emission_rate += 7 * calculate_hotspot_influence(
                    row, column, 45, 20, 10
                )

                emission_rate += 9 * calculate_hotspot_influence(
                    row, column, 30, 48, 9
                )

                emission_rate *= traffic_activity

                emission_rate += random.uniform(0, 0.5)

                # Calculate horizontal wind speed
                horizontal_wind = (
                    2.5
                    + 0.5 * math.sin(hour / 6)
                    + random.uniform(-0.2, 0.2)
                )

                # Calculate vertical wind speed
                vertical_wind = (
                    1.0
                    + 0.4 * math.cos(hour / 8)
                    + random.uniform(-0.2, 0.2)
                )

                # Add small spatial wind variations
                horizontal_wind += 0.2 * math.sin(row / 10)
                vertical_wind += 0.2 * math.cos(column / 10)

                csv_writer.writerow([
                    hour,
                    row,
                    column,
                    round(emission_rate, 3),
                    round(horizontal_wind, 3),
                    round(vertical_wind, 3),
                    round(temperature, 2),
                    round(humidity, 2)
                ])


# ==========================================
# Save Dataset Information
# ==========================================

dataset_metadata = {

    "project": "SmogCast",

    "dataset_type": "Synthetic",

    "location_reference": "Lahore-inspired grid",

    "rows": grid_rows,

    "columns": grid_columns,

    "simulation_hours": total_hours,

    "time_step_hours": 1,

    "random_seed": random_seed,

    "initial_conditions": {

        "file": "initial_conditions.csv",

        "variable": "PM2.5",

        "unit": "micrograms_per_cubic_meter"
    },

    "hourly_inputs": {

        "file": "hourly_forcing.csv",

        "emission_unit": "micrograms_per_cubic_meter_per_hour",

        "wind_unit": "meters_per_second",

        "temperature_unit": "degrees_Celsius",

        "humidity_unit": "percent"
    }
}

metadata_path = os.path.join(
    dataset_folder, "metadata.json"
)

with open(metadata_path, "w") as file:

    json.dump(dataset_metadata, file, indent=4)


# ==========================================
# Display Dataset Generation Summary
# ==========================================

print("\nSmogCast dataset generated successfully!")

print("Grid size:", grid_rows, "x", grid_columns)

print("Total grid cells:", grid_rows * grid_columns)

print("Simulation duration:", total_hours, "hours")

print("Random seed:", random_seed)

print("\nDataset folder:", dataset_folder)

print("\nGenerated files:")

print("- initial_conditions.csv")

print("- hourly_forcing.csv")

print("- metadata.json")

print("\nDataset generation completed!")
