import os
import re
import matplotlib.pyplot as plt
from datetime import datetime

# ======== USER CONFIGURATION =========
LOG_DIRECTORY = r"./results/logs"           # Directory containing log files
RESULTS_DIRECTORY = r"./results/plots"      # Directory where plots will be saved
FIXED_DURATION_SEC = 12                     # X-axis for chamber pressure plots (seconds)
# =====================================

def parse_log_file(filepath):
    pressure_times = []
    pressure_values = []
    source_counts = []

    pump_times = []
    shaft_speeds = []
    outlet_pressures = []

    with open(filepath, "r") as f:
        for line in f:
            timestamp_match = re.match(r"(\d{4}-\d{2}-\d{2} \d{2}:\d{2}:\d{2}\.\d+)", line)
            if not timestamp_match:
                continue

            timestamp_str = timestamp_match.group(1)

            try:
                timestamp = datetime.strptime(timestamp_str[:26], "%Y-%m-%d %H:%M:%S.%f")
            except ValueError:
                continue

            if "[Controller]" not in line:
                continue

            # Voted chamber pressure, with the number of transducers that contributed
            pressure_match = re.search(
                r"ChamberPressure=([-\d\.]+) bar \(voted from (\d+) of", line
            )
            if pressure_match:
                pressure_times.append(timestamp)
                pressure_values.append(float(pressure_match.group(1)))
                source_counts.append(int(pressure_match.group(2)))

            # Turbopump state
            pump_match = re.search(
                r"ShaftSpeed=([-\d\.]+) rpm, InletPressure=([-\d\.]+) bar, OutletPressure=([-\d\.]+) bar",
                line,
            )
            if pump_match:
                pump_times.append(timestamp)
                shaft_speeds.append(float(pump_match.group(1)))
                outlet_pressures.append(float(pump_match.group(3)))

    return (pressure_times, pressure_values, source_counts,
            pump_times, shaft_speeds, outlet_pressures)


def elapsed_seconds(times):
    t0 = times[0]
    return [(t - t0).total_seconds() for t in times]


def plot_chamber_pressure(output_dir, times, values, source_counts):
    if not times:
        return

    seconds = elapsed_seconds(times)

    fig, (ax_p, ax_n) = plt.subplots(
        2, 1, sharex=True, figsize=(9, 6), gridspec_kw={"height_ratios": [3, 1]}
    )

    ax_p.plot(seconds, values, label="Voted chamber pressure")
    ax_p.set_ylabel("Chamber pressure (bar)")
    ax_p.set_title("Voted Chamber Pressure")
    ax_p.grid(True)
    ax_p.legend(loc="lower right")

    # How many transducers survived to contribute to each vote.
    ax_n.step(seconds, source_counts, where="post", color="tab:red")
    ax_n.set_ylabel("Transducers\nvoting")
    ax_n.set_xlabel("Time (seconds)")
    ax_n.set_ylim(0, 3.5)
    ax_n.set_yticks([0, 1, 2, 3])
    ax_n.grid(True)

    ax_n.set_xlim(0, FIXED_DURATION_SEC)
    fig.tight_layout()
    fig.savefig(os.path.join(output_dir, "chamber_pressure.png"))
    plt.close(fig)


def plot_turbopump(output_dir, times, shaft_speeds, outlet_pressures):
    if not times:
        return

    seconds = elapsed_seconds(times)

    fig, ax_speed = plt.subplots(figsize=(9, 4))

    ax_speed.plot(seconds, shaft_speeds, color="tab:blue", label="Shaft speed")
    ax_speed.set_xlabel("Time (seconds)")
    ax_speed.set_ylabel("Shaft speed (rpm)", color="tab:blue")
    ax_speed.tick_params(axis="y", labelcolor="tab:blue")
    ax_speed.set_xlim(0, FIXED_DURATION_SEC)
    ax_speed.grid(True)

    ax_outlet = ax_speed.twinx()
    ax_outlet.plot(seconds, outlet_pressures, color="tab:orange", label="Discharge pressure")
    ax_outlet.set_ylabel("Discharge pressure (bar)", color="tab:orange")
    ax_outlet.tick_params(axis="y", labelcolor="tab:orange")

    ax_speed.set_title("Turbopump State")
    fig.tight_layout()
    fig.savefig(os.path.join(output_dir, "turbopump_state.png"))
    plt.close(fig)


def main():
    # Results directory should exists
    os.makedirs(RESULTS_DIRECTORY, exist_ok=True)

    # Check all log files
    for filename in os.listdir(LOG_DIRECTORY):
        if not filename.endswith(".log"):
            continue

        log_path = os.path.join(LOG_DIRECTORY, filename)
        base_name = os.path.splitext(filename)[0]

        output_dir = os.path.join(RESULTS_DIRECTORY, base_name)
        os.makedirs(output_dir, exist_ok=True)

        (pressure_times, pressure_values, source_counts,
         pump_times, shaft_speeds, outlet_pressures) = parse_log_file(log_path)

        plot_chamber_pressure(output_dir, pressure_times, pressure_values, source_counts)
        plot_turbopump(output_dir, pump_times, shaft_speeds, outlet_pressures)

        print(f"Processed {filename}")


if __name__ == "__main__":
    main()
