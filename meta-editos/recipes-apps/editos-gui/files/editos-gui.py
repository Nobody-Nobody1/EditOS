#!/usr/bin/env python3
import tkinter as tk

root = tk.Tk()
root.title("EditOS")
root.geometry("800x480")

label = tk.Label(root, text="Welcome to EditOS!", font=("Arial", 24))
label.pack(pady=40)

root.mainloop()