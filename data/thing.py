from datetime import datetime, timedelta
import random

# Configuration for the year span
start_date = datetime(2026, 1, 1)
end_date = datetime(2026, 12, 31)

# Starting values (Height: 185.00, Base Weight: 82.50)
height = 185.00
current_weight = 82.50

records = []
current_date = start_date

# Loop through every day of the year
while current_date <= end_date:
  # Add small random daily weight fluctuation (e.g., between -0.3 and +0.3 kg/lbs)
  current_weight += random.uniform(-0.3, 0.3)

  # Format date as D-M-YYYY (matching your 2-10-2026 style)
  date_str = f"{current_date.day}-{current_date.month}-{current_date.year}"

  # Combine into the requested format: height, weight, date
  record = f"{height:.2f},{current_weight:.2f},{date_str}"
  records.append(record)

  current_date += timedelta(days=1)

# Join all records with semicolons
output_string = ";".join(records)

# Print the result (or write it to a file)
print(output_string)