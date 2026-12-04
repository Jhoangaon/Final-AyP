import javax.swing.*;
import java.awt.*;
import java.awt.event.ActionEvent;
import java.awt.event.WindowAdapter;
import java.awt.event.WindowEvent;
import java.io.File;
import java.nio.charset.StandardCharsets;
import java.nio.file.*;
import java.util.concurrent.atomic.AtomicReference;

public class ControladorSnake extends JFrame {

    private final AtomicReference<String> comandoPendiente = new AtomicReference<>(null);
    private final File carpetaProyecto;
    private final Path rutaArchivo;
    private final JLabel etiquetaEstado;
    private Process procesoPython;
    private Process procesoCpp;

    public ControladorSnake() {
        File carpetaLocal = new File("C:\\Final AyP");
        this.carpetaProyecto = carpetaLocal.exists() ? carpetaLocal : new File(".").getAbsoluteFile();
        this.rutaArchivo = Paths.get(carpetaProyecto.getAbsolutePath(), "input.txt");

        setTitle("Controlador Snake - Java");
        setSize(400, 220);
        setDefaultCloseOperation(JFrame.EXIT_ON_CLOSE);
        setAlwaysOnTop(true);

        Dimension pantalla = Toolkit.getDefaultToolkit().getScreenSize();
        setLocation(Math.min(pantalla.width - 420, 860), 100);

        JPanel panel = new JPanel(new BorderLayout(10, 10));
        panel.setBackground(new Color(24, 24, 28));
        panel.setBorder(BorderFactory.createEmptyBorder(15, 15, 15, 15));

        JLabel titulo = new JLabel("CONTROL DE MANDO - SNAKE", SwingConstants.CENTER);
        titulo.setForeground(new Color(80, 220, 120));
        titulo.setFont(new Font("Consolas", Font.BOLD, 18));

        JLabel instrucciones = new JLabel(
                "<html><center>Usa <b>Flechas</b> o <b>W A S D</b> para mover<br>Presiona <b>R</b> para reiniciar partida</center></html>",
                SwingConstants.CENTER);
        instrucciones.setForeground(Color.LIGHT_GRAY);
        instrucciones.setFont(new Font("SansSerif", Font.PLAIN, 13));

        etiquetaEstado = new JLabel("Dirección actual: LISTO", SwingConstants.CENTER);
        etiquetaEstado.setForeground(new Color(255, 210, 80));
        etiquetaEstado.setFont(new Font("Consolas", Font.BOLD, 15));

        panel.add(titulo, BorderLayout.NORTH);
        panel.add(instrucciones, BorderLayout.CENTER);
        panel.add(etiquetaEstado, BorderLayout.SOUTH);

        add(panel);

        configurarControles(panel);
        iniciarHiloEscritor();
        iniciarModulosExternos();

        addWindowListener(new WindowAdapter() {
            @Override
            public void windowClosing(WindowEvent e) {
                if (procesoPython != null && procesoPython.isAlive()) procesoPython.destroyForcibly();
                if (procesoCpp != null && procesoCpp.isAlive()) procesoCpp.destroyForcibly();
            }
        });
    }

    private void iniciarModulosExternos() {
        try {
            // 0. Cerrar instancias previas para evitar conflictos en estado.txt
            new ProcessBuilder("taskkill", "/F", "/IM", "python.exe").start().waitFor();
            new ProcessBuilder("taskkill", "/F", "/IM", "py.exe").start().waitFor();
            new ProcessBuilder("taskkill", "/F", "/IM", "InterfazSnake.exe").start().waitFor();

            // 1. Iniciar motor lógico en Python
            try {
                procesoPython = new ProcessBuilder("py", "MotorSnake.py")
                        .directory(carpetaProyecto)
                        .start();
            } catch (Exception e) {
                procesoPython = new ProcessBuilder("python", "MotorSnake.py")
                        .directory(carpetaProyecto)
                        .start();
            }

            // 2. Compilar InterfazSnake.cpp solo si no existe el .exe
            File exeCpp = new File(carpetaProyecto, "InterfazSnake.exe");
            if (!exeCpp.exists()) {
                new ProcessBuilder("g++", "InterfazSnake.cpp", "-o", "InterfazSnake.exe", "-lgdi32", "-mwindows", "-static")
                        .directory(carpetaProyecto)
                        .start()
                        .waitFor();
            }

            // 3. Abrir ventana gráfica de C++
            procesoCpp = new ProcessBuilder(exeCpp.getAbsolutePath())
                    .directory(carpetaProyecto)
                    .start();

        } catch (Exception ex) {
            etiquetaEstado.setText("Error al iniciar módulos externos");
        }
    }

    private void configurarControles(JComponent componente) {
        InputMap im = componente.getInputMap(JComponent.WHEN_IN_FOCUSED_WINDOW);
        ActionMap am = componente.getActionMap();

        vincularTecla(im, am, "UP", "UP");
        vincularTecla(im, am, "W", "UP");

        vincularTecla(im, am, "DOWN", "DOWN");
        vincularTecla(im, am, "S", "DOWN");

        vincularTecla(im, am, "LEFT", "LEFT");
        vincularTecla(im, am, "A", "LEFT");

        vincularTecla(im, am, "RIGHT", "RIGHT");
        vincularTecla(im, am, "D", "RIGHT");

        vincularTecla(im, am, "R", "RESTART");
    }

    private void vincularTecla(InputMap im, ActionMap am, String tecla, String direccion) {
        im.put(KeyStroke.getKeyStroke(tecla), direccion);
        am.put(direccion, new AbstractAction() {
            @Override
            public void actionPerformed(ActionEvent e) {
                comandoPendiente.set(direccion);
                etiquetaEstado.setText("Dirección actual: " + direccion);
            }
        });
    }

    private void iniciarHiloEscritor() {
        Thread hilo = new Thread(() -> {
            String ultimoEscrito = "";
            while (true) {
                String cmd = comandoPendiente.getAndSet(null);
                if (cmd != null && (!cmd.equals(ultimoEscrito) || cmd.equals("RESTART"))) {
                    try {
                        Files.writeString(rutaArchivo, cmd, StandardCharsets.UTF_8,
                                StandardOpenOption.CREATE, StandardOpenOption.TRUNCATE_EXISTING);
                        ultimoEscrito = cmd.equals("RESTART") ? "" : cmd;
                    } catch (Exception ignored) {
                        comandoPendiente.compareAndSet(null, cmd);
                    }
                }
                try {
                    Thread.sleep(5);
                } catch (InterruptedException e) {
                    break;
                }
            }
        });
        hilo.setDaemon(true);
        hilo.start();
    }

    public static void main(String[] args) {
        SwingUtilities.invokeLater(() -> {
            ControladorSnake ventana = new ControladorSnake();
            ventana.setVisible(true);
        });
    }
}