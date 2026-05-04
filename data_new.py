import json
import pandas as pd
import matplotlib.pyplot as plt
from matplotlib.animation import FuncAnimation

# read
file_path = r'C:\Users\Andy\Desktop\0608_final\sensor_data_sim.json'

fig, axs = plt.subplots(3, 2, figsize=(12, 12))
axs = axs.flatten()

# each subplot
plots_config = [
    ("MQ2", "Time (sec)", "Value", "blue"),
    ("MQ7", "Time (sec)", "Value", "green"),
    ("Temperature", "Time (sec)", "°C", "red"),
    ("Humidity", "Time (sec)", "%", "orange"),
    ("TSW30", "Time (sec)", "Value", "purple"),
    ("Distance", "Time (sec)", "cm", "black"),
]

# initial plot 
lines = []
for ax, (title, xlabel, ylabel, color) in zip(axs, plots_config):
    line, = ax.plot([], [], label=title, color=color, marker='o')
    ax.set_title(title)
    ax.set_xlabel(xlabel)
    ax.set_ylabel(ylabel)
    ax.grid()
    lines.append(line)

plt.subplots_adjust(hspace=0.5, wspace=0.3)

# update func.
def updateRealTimeDataInList(frame_number):
    with open(file_path, 'r') as file:
        data = json.load(file)
        
    df = pd.DataFrame(data)

    # update
    for i, col in enumerate(['MQ2', 'MQ7', 'Temp', 'Humid', 'TSW30', 'Dist']):
        lines[i].set_data(df.index, df[col])
        axs[i].relim()
        axs[i].autoscale_view()
    

# animation
capture_updated_data_on_Plot = FuncAnimation(fig, updateRealTimeDataInList, interval=1000, cache_frame_data=False)

plt.show()
