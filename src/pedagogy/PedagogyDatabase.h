#pragma once
#include <juce_core/juce_core.h>
#include <map>

namespace mctonelab
{

struct PedagogyEntry
{
    juce::String titleEs;
    juce::String emulatingEs;
    juce::String whatItDoesEs;
    juce::String proTipEs;

    juce::String titleEn;
    juce::String emulatingEn;
    juce::String whatItDoesEn;
    juce::String proTipEn;
};

class PedagogyDatabase
{
public:
    static const PedagogyEntry& get (const juce::String& key)
    {
        static const std::map<juce::String, PedagogyEntry> db = {
            { "welcome", {
                juce::String::fromUTF8 ("Don key Guitar Amp — Laboratorio Pedagógico de Tono"),
                juce::String::fromUTF8 ("Cadena completa de guitarra: Pedales + Amplificador + Cabina + Micrófono"),
                juce::String::fromUTF8 ("Haz clic o pasa el cursor sobre cualquier pedal, amplificador, cabina o micrófono para aprender qué hace en la señal de tu guitarra y qué equipo clásico está emulando."),
                "Prueba activar el Green Screamer delante del canal Crunch (UK) para apretar los graves en riffs de rock.",
                juce::String::fromUTF8 ("Don key Guitar Amp — Pedagogical Tone Lab"),
                "Full Guitar Signal Chain: Pedals + Tube Amp + Cabinet + Microphone",
                "Click or hover over any pedal, amplifier, cabinet, or microphone to learn how it shapes your guitar signal and what classic hardware it emulates.",
                "Try engaging Green Screamer in front of Crunch (UK) to tighten low-end mud on rock riffs."
            }},
            { "gate", {
                "Puerta de Ruido (Noise Gate)",
                juce::String::fromUTF8 ("Emula: Puerta analógica de estudio con envolvente rápida"),
                juce::String::fromUTF8 ("Silencia automáticamente el zumbido de pastillas single-coil o el ruido de alta ganancia cuando dejas de tocar, cerrando el paso de señal por debajo del umbral (Threshold)."),
                "Ajusta el Threshold justo por encima del ruido de fondo para no cortar el sustain natural de las notas suaves.",
                "Noise Gate",
                "Emulates: Fast-envelope studio analog noise gate",
                "Automatically mutes single-coil hum or high-gain hiss when you stop playing by attenuating signals below the threshold.",
                "Set Threshold just above your guitar's idle hum so soft sustained notes aren't cut off prematurely."
            }},
            { "od", {
                "Green Screamer (Overdrive)",
                "Emula: Ibanez TS808 Tube Screamer (1979)",
                juce::String::fromUTF8 ("Usa recorte suave simétrico de diodos (estilo op-amp JRC4558) y un realce característico en medios (~720 Hz) mientras recorta subgraves. Esto empuja la guitarra al frente de la mezcla sin saturación fangosa."),
                juce::String::fromUTF8 ("Úsalo con Drive bajo (20-35%) y Level alto (70%+) como 'clean boost' para empujar un amplificador valvular."),
                "Green Screamer (Overdrive)",
                "Emulates: Ibanez TS808 Tube Screamer (1979)",
                "Uses symmetrical diode soft-clipping (JRC4558 op-amp style) with a signature ~720 Hz mid-hump and bass roll-off. Tightens low-end mud and helps guitars cut through dense mixes.",
                "Run Drive low (20-35%) and Level high (70%+) as a tight boost in front of a crunch or lead amp."
            }},
            { "fuzz", {
                "Big Fuzz (Fuzz / Sustainer)",
                juce::String::fromUTF8 ("Emula: Electro-Harmonix Big Muff Pi (años 70)"),
                juce::String::fromUTF8 ("Encadena múltiples etapas de saturación de transistores creando una onda casi cuadrada con sustain infinito tipo violín, seguida de un filtro pasivo que recorta medios (~1 kHz) y realza graves y agudos."),
                juce::String::fromUTF8 ("Ideal para solos líricos o riffs stoner/shoegaze. Combínalo con el amplificador en Clean para mantener definición."),
                "Big Fuzz (Fuzz / Sustainer)",
                "Emulates: Electro-Harmonix Big Muff Pi (1970s)",
                "Cascades multiple transistor clipping stages for violin-like sustain and thick harmonic saturation, followed by a passive tone stack that scoops ~1 kHz mids.",
                "Great for singing lead sustain or wall-of-sound riffs. Pair with a Clean amp voicing for maximum clarity."
            }},
            { "chorus", {
                juce::String::fromUTF8 ("Analog Chorus (Modulación BBD)"),
                "Emula: Boss CE-2 Chorus (1979)",
                juce::String::fromUTF8 ("Divide la señal y modula una copia con un retardo corto analógico Bucket-Brigade (BBD) controlado por un LFO senoidal, creando un efecto estéreo cálido y envolvente con caída suave de agudos."),
                juce::String::fromUTF8 ("Para arpegios limpios estilo años 80, usa Rate lento y Depth medio."),
                "Analog Chorus (BBD Modulation)",
                "Emulates: Boss CE-2 Chorus (1979)",
                "Splits the signal and modulates a short Bucket-Brigade Device (BBD) delay line with a smooth LFO, producing lush stereo width and warm analog pitch shimmer.",
                "For classic 80s clean arpeggios, keep Rate slow and Depth around 50%."
            }},
            { "delay", {
                juce::String::fromUTF8 ("Tape Echo (Eco de Cinta Magnética)"),
                "Emula: Roland RE-201 Space Echo (1974)",
                juce::String::fromUTF8 ("Simula un bucle de cinta magnética: cada repetición pasa por saturación de cinta, un filtro paso bajos (~3.1 kHz) y una leve modulación de velocidad (wow/flutter), logrando ecos orgánicos que no compiten con la nota directa."),
                "Un tiempo corto (~110 ms) con poco Mix crea un 'slapback' vintage ideal para rockabilly y blues.",
                "Tape Echo (Magnetic Tape Delay)",
                "Emulates: Roland RE-201 Space Echo (1974)",
                "Models a magnetic tape loop: each repeat passes through warm tape saturation, high-frequency roll-off (~3.1 kHz), and subtle wow/flutter pitch drift so echoes sit naturally behind your playing.",
                "Try a short delay time (~110 ms) with low Mix for a classic vintage slapback."
            }},
            { "amp", {
                "Preamplificador Valvular (Tube Amp)",
                "Emula: Clean (Fender Blackface) / Crunch (Marshall Plexi) / Lead (High-Gain)",
                juce::String::fromUTF8 ("Aplica saturación asimétrica de válvulas (armónicos pares e impares) y una etapa de ecualización activa de 3 bandas (Bass, Mid, Treble) que define el carácter base antes de llegar al altavoz."),
                juce::String::fromUTF8 ("En Crunch o Lead, bajar el Bass y subir el Mid mejora muchísimo la articulación de las cuerdas graves."),
                "Tube Preamp / Power Amp",
                "Emulates: Clean (Fender Blackface) / Crunch (Marshall Plexi) / Lead (High-Gain)",
                "Applies asymmetric tube saturation (even + odd harmonics) and a 3-band tone stack (Bass, Mid, Treble) shaping the core amp voice before the speaker cabinet.",
                "On Crunch or Lead voicings, trimming Bass slightly and boosting Mid dramatically improves note definition."
            }},
            { "cab_0", {
                juce::String::fromUTF8 ("Cabina: British 4x12 V30 (Convolución IR)"),
                "Emula: Marshall 1960BV 4x12 con parlantes Celestion Vintage 30",
                juce::String::fromUTF8 ("La cabina actúa como un filtro acústico complejo: su caja cerrada da pegada en 100 Hz y los conos V30 aportan un mordiente agresivo en 2.4 kHz y un corte natural por encima de 5.5 kHz, eliminando la 'chicharra' digital."),
                juce::String::fromUTF8 ("El estándar absoluto para rock clásico, hard rock y metal moderno."),
                "Cabinet: British 4x12 V30 (IR Convolution)",
                "Emulates: Marshall 1960BV 4x12 loaded with Celestion Vintage 30s",
                "A speaker cabinet acts as a complex acoustic filter: closed-back resonance adds tight 100 Hz punch while V30 cones deliver an aggressive 2.4 kHz bite and natural roll-off above 5.5 kHz.",
                "The industry standard for classic rock, hard rock, and modern metal."
            }},
            { "cab_1", {
                juce::String::fromUTF8 ("Cabina: American 2x12 Twin (Convolución IR)"),
                "Emula: Fender Twin Reverb 2x12 con parlantes Jensen C12K",
                juce::String::fromUTF8 ("Diseño open-back (trasera abierta) con graves profundos y redondos, medios ligeramente recortados (620 Hz) y agudos cristalinos hasta 6.5 kHz."),
                juce::String::fromUTF8 ("La mejor opción para limpios funk, jazz, country y para recibir pedales de fuzz u overdrive."),
                "Cabinet: American 2x12 Twin (IR Convolution)",
                "Emulates: Fender Twin Reverb 2x12 with Jensen C12K speakers",
                "Open-back cabinet design with deep round lows, slightly scooped 620 Hz mids, and sparkling highs up to 6.5 kHz.",
                "Ideal for glassy cleans, funk, country, and as a pedal platform."
            }},
            { "cab_2", {
                juce::String::fromUTF8 ("Cabina: British 2x12 Blue (Convolución IR)"),
                "Emula: Vox AC30 2x12 con parlantes Celestion Alnico Blue",
                juce::String::fromUTF8 ("Imán de Alnico que ofrece compresión musical natural, medios cantarines (1.3 kHz) y un brillo tipo campana ('chime') en 2.9 kHz."),
                juce::String::fromUTF8 ("Perfecta para indie, pop británico, delays estilo U2 y crunch abierto."),
                "Cabinet: British 2x12 Blue (IR Convolution)",
                "Emulates: Vox AC30 2x12 with Celestion Alnico Blue speakers",
                "Alnico magnet speakers deliver musical compression, singing 1.3 kHz mids, and signature bell-like chime around 2.9 kHz.",
                "Perfect for indie, Brit-pop, ambient delays, and chimey crunch."
            }},
            { "cab_3", {
                juce::String::fromUTF8 ("Cabina: Modern 4x12 G12T (Convolución IR)"),
                "Emula: Cabina 4x12 moderna con parlantes Celestion G12T-75",
                juce::String::fromUTF8 ("Graves extendidos (88 Hz), recorte pronunciado de medios (540 Hz) y agudos afilados (3.6 kHz) para afinaciones graves y riffs rápidos."),
                juce::String::fromUTF8 ("Si el sonido se siente muy oscuro con un micrófono Ribbon, esta cabina devuelve presencia inmediata."),
                "Cabinet: Modern 4x12 G12T (IR Convolution)",
                "Emulates: Modern 4x12 loaded with Celestion G12T-75 speakers",
                "Extended sub-punch (88 Hz), pronounced 540 Hz mid-scoop, and crisp 3.6 kHz sizzle tailored for tight high-gain riffing.",
                "Pairs great with darker ribbon mics when you still want aggressive pick attack."
            }},
            { "mic_0", {
                juce::String::fromUTF8 ("Micrófono: Dynamic 57"),
                juce::String::fromUTF8 ("Emula: Shure SM57 (Cardioide Dinámico)"),
                juce::String::fromUTF8 ("El micrófono más grabado de la historia en amplificadores de guitarra. Tiene un realce natural de presencia en 4.8 kHz y atenúa graves extremos, logrando que la guitarra corte en cualquier mezcla."),
                juce::String::fromUTF8 ("Colócalo cerca del centro (Axis bajo) para ataque agresivo, o muévelo hacia el borde para suavizar agudos."),
                "Microphone: Dynamic 57",
                "Emulates: Shure SM57 (Dynamic Cardioid)",
                "The most recorded guitar amp mic in history. Features a natural 4.8 kHz presence peak and tight low-end roll-off so guitars cut effortlessly.",
                "Place near the center (low Axis) for aggressive bite, or move toward the cone edge to tame fizz."
            }},
            { "mic_1", {
                juce::String::fromUTF8 ("Micrófono: Ribbon 121"),
                "Emula: Royer R-121 (Cinta / Figura-8)",
                juce::String::fromUTF8 ("Captura un sonido cálido, grande y tridimensional con graves ricos (180 Hz) y agudos sedosos sin estridencias digitales."),
                juce::String::fromUTF8 ("Ideal cuando una distorsión suena demasiado filosa con un micrófono dinámico."),
                "Microphone: Ribbon 121",
                "Emulates: Royer R-121 (Figure-8 Ribbon)",
                "Captures warm, rich low-mids (180 Hz) and smooth, natural high-frequency roll-off with zero harshness.",
                "A lifesaver whenever high-gain tones sound too brittle with a dynamic mic."
            }},
            { "mic_2", {
                juce::String::fromUTF8 ("Micrófono: Condenser 414"),
                "Emula: AKG C414 (Condensador de Diafragma Grande)",
                juce::String::fromUTF8 ("Respuesta amplia, rápida y detallada en todo el espectro, con aire cristalino por encima de 6.5 kHz."),
                juce::String::fromUTF8 ("Excelente para guitarras limpias, guitarras electroacústicas y captación de ambiente de sala."),
                "Microphone: Condenser 414",
                "Emulates: AKG C414 (Large-Diaphragm Condenser)",
                "Wide, fast, and detailed frequency response with airy top-end clarity above 6.5 kHz.",
                "Superb for sparkling clean tones and capturing natural studio room ambience."
            }},
            { "mic_3", {
                juce::String::fromUTF8 ("Micrófono: Dynamic 421"),
                juce::String::fromUTF8 ("Emula: Sennheiser MD 421 (Dinámico de Estudio)"),
                juce::String::fromUTF8 ("Ofrece más cuerpo en graves-medios (220 Hz) que un SM57 manteniendo un ataque firme en 3.9 kHz."),
                juce::String::fromUTF8 ("Un clásico en estudio para guitarras rítmicas pesadas con mucho cuerpo."),
                "Microphone: Dynamic 421",
                "Emulates: Sennheiser MD 421 (Studio Dynamic)",
                "Delivers fuller low-mids (220 Hz) than an SM57 while retaining tight 3.9 kHz upper-mid punch.",
                "A studio favorite for thick, heavy rhythm guitars."
            }},
            { "mic_placement", {
                juce::String::fromUTF8 ("Posición del Micrófono (Eje y Distancia)"),
                juce::String::fromUTF8 ("Física Acústica: Eje (Centro ↔ Borde) + Efecto de Proximidad"),
                juce::String::fromUTF8 ("AXIS (Centro → Borde): El centro del cono (dust cap) emite agudos directos y brillantes; el borde del cono suaviza los agudos. DISTANCE (Cerca → Sala): Al acercar el micrófono aparece el Efecto de Proximidad (refuerzo de graves); al alejarlo entra la reverberación natural de la sala."),
                "Experimenta moviendo Axis al 30% y Distance al 20% para un sonido de estudio realista.",
                "Microphone Placement (Axis & Distance)",
                juce::String::fromUTF8 ("Acoustic Physics: Cone Axis (Center ↔ Edge) + Proximity Effect"),
                juce::String::fromUTF8 ("AXIS (Center → Edge): The speaker dust cap radiates bright highs; moving toward the cone edge warms the tone. DISTANCE (Close → Room): Close miking boosts bass via the Proximity Effect; pulling back blends natural studio room ambience."),
                "Try Axis around 30% and Distance around 20% for a classic studio-miked feel."
            }}
        };

        auto it = db.find (key);
        if (it != db.end())
            return it->second;
        return db.at ("welcome");
    }
};

} // namespace mctonelab
