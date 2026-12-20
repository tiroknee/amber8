"""Optional Tk keyboard host. Run from the project root after make build/native/receiver."""
import subprocess
import tkinter as tk

root = tk.Tk()
root.title("Amber8 / RNET")
screen = tk.Label(root, borderwidth=0)
screen.pack()
with subprocess.Popen(["build/native/receiver", "--stream"], stdin=subprocess.PIPE,
                      stdout=subprocess.PIPE) as app:
    def update(event=None):
        if event:
            app.stdin.write((event.keysym + "\n").encode())
            app.stdin.flush()
        header = app.stdout.readline()
        if not header:
            root.destroy()
        elif header == b"P6\n":
            data = header + app.stdout.readline() + app.stdout.readline()
            screen.image = tk.PhotoImage(data=data + app.stdout.read(640*360*3), format="ppm")
            screen.configure(image=screen.image)

    root.bind("<KeyPress>", update)
    update()
    root.mainloop()
