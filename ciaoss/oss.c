#include <linux/module.h>
#include <linux/fs.h>       
#include <linux/uaccess.h>  
#include <linux/cdev.h>     
#include <linux/ioctl.h>    
#include <linux/slab.h>     
#include <linux/sched.h>    
#include <linux/err.h>      // Fuer IS_ERR

// --- ALSA HEADERS ---
#include <sound/core.h>     
#include <sound/pcm.h>      
#include <sound/initval.h>  
// --------------------

MODULE_LICENSE("GPL");
MODULE_AUTHOR("AI Assistant");
MODULE_DESCRIPTION("Stabile /dev/dsp Simulation leitet Audio an eine virtuelle ALSA-Karte um.");

#define DEVICE_NAME "dsp"
#define MINOR_COUNT 1

// --- OSS IOCTL Definitions ---
#define SOUND_PCM_WRITE_CHANNELS    _IOW('P', 6, int)
#define SOUND_PCM_WRITE_BITS        _IOW('P', 5, int)
#define SOUND_PCM_WRITE_RATE        _IOW('P', 4, int)
// -----------------------------

// --- Globale und OSS/ALSA Strukturen ---
static dev_t sim_dsp_dev_number;
static struct cdev sim_dsp_cdev;

static struct snd_card *sim_dsp_card;
static struct snd_pcm *sim_dsp_pcm;

// Spezifische Hardware-Einschraenkungen
#define BUFFER_SIZE (16 * 1024) 
#define PERIOD_SIZE (4 * 1024)

// --- Stream-spezifische Daten ---
struct dsp_runtime {
    unsigned int rate;
    unsigned int channels;
    unsigned int bits;
};

// --- Funktions-Prototypen (Vorwärtsdeklaration) ---
// Notwendig, da die fops-Struktur die Funktionen vor ihrer eigentlichen Definition nutzt.
static int sim_dsp_open(struct inode *inode, struct file *file);
static int sim_dsp_release(struct inode *inode, struct file *file);
static ssize_t sim_dsp_write(struct file *file, const char __user *buf, size_t count, loff_t *ppos);
static long sim_dsp_ioctl(struct file *file, unsigned int cmd, unsigned long arg);


// ----------------------------------------------------------------------
// --- ALSA PCM-Operationen (Für snd_pcm_ops) ---
// ----------------------------------------------------------------------

static int sim_dsp_pcm_prepare(struct snd_pcm_substream *substream)
{
    printk(KERN_INFO "SIM_DSP_ALSA: PCM-Stream vorbereitet.\n");
    return 0;
}

static int sim_dsp_pcm_trigger(struct snd_pcm_substream *substream, int cmd)
{
    printk(KERN_INFO "SIM_DSP_ALSA: PCM-Stream Trigger: %s.\n", (cmd == SNDRV_PCM_TRIGGER_START) ? "START" : "STOP");
    return 0;
}

static int sim_dsp_pcm_hw_params(struct snd_pcm_substream *substream, struct snd_pcm_hw_params *hw_params)
{
    int err;
    struct dsp_runtime *rt = substream->runtime->private_data;

    err = snd_pcm_lib_malloc_pages(substream, params_buffer_bytes(hw_params));
    if (err < 0) return err;

    snd_pcm_hw_constraint_minmax(substream->runtime, SNDRV_PCM_HW_PARAM_RATE, rt->rate, rt->rate);
    snd_pcm_hw_constraint_minmax(substream->runtime, SNDRV_PCM_HW_PARAM_CHANNELS, rt->channels, rt->channels);

    printk(KERN_INFO "SIM_DSP_ALSA: HW-Params gesetzt: Rate=%u, Bits=%u, Channels=%u.\n", 
           rt->rate, rt->bits, rt->channels);
    return 0;
}

static int sim_dsp_pcm_open(struct snd_pcm_substream *substream)
{
    struct snd_pcm_runtime *runtime = substream->runtime;
    struct dsp_runtime *rt;
    int err;
    
    rt = kzalloc(sizeof(*rt), GFP_KERNEL);
    if (!rt) return -ENOMEM;
    
    // Standardwerte uebernehmen (von OSS)
    rt->rate = 44100;
    rt->bits = 16;
    rt->channels = 2;
    runtime->private_data = rt;

    runtime->hw.info = SNDRV_PCM_INFO_MMAP | SNDRV_PCM_INFO_INTERLEAVED | SNDRV_PCM_INFO_RESUME;
    runtime->hw.formats = SNDRV_PCM_FMTBIT_S16_LE;
    runtime->hw.rates = SNDRV_PCM_RATE_CONTINUOUS | SNDRV_PCM_RATE_44100;
    runtime->hw.rate_min = 44100;
    runtime->hw.rate_max = 44100; 
    runtime->hw.channels_min = 2;
    runtime->hw.channels_max = 2; 
    runtime->hw.buffer_bytes_max = BUFFER_SIZE;
    runtime->hw.period_bytes_min = PERIOD_SIZE;
    runtime->hw.period_bytes_max = PERIOD_SIZE;
    runtime->hw.periods_min = 4;
    runtime->hw.periods_max = 4; 
    
    err = snd_pcm_hw_constraint_integer(runtime, SNDRV_PCM_HW_PARAM_PERIODS);
    if (err < 0) return err;
    
    printk(KERN_INFO "SIM_DSP_ALSA: PCM-Stream geoeffnet.\n");
    return 0;
}

static int sim_dsp_pcm_close(struct snd_pcm_substream *substream)
{
    kfree(substream->runtime->private_data);
    printk(KERN_INFO "SIM_DSP_ALSA: PCM-Stream geschlossen.\n");
    return 0;
}

static snd_pcm_uframes_t sim_dsp_pcm_pointer(struct snd_pcm_substream *substream)
{
    return 0; 
}


static const struct snd_pcm_ops sim_dsp_pcm_ops = {
    .open           = sim_dsp_pcm_open,
    .close          = sim_dsp_pcm_close,
    .ioctl          = snd_pcm_lib_ioctl,
    .hw_params      = sim_dsp_pcm_hw_params,
    .prepare        = sim_dsp_pcm_prepare,
    .trigger        = sim_dsp_pcm_trigger,
    .pointer        = sim_dsp_pcm_pointer,
    // .page wird weggelassen, um den Kompilierungsfehler zu beheben.
};

// ----------------------------------------------------------------------
// --- ALSA Device Setup ---
// ----------------------------------------------------------------------

static int sim_dsp_new_pcm(void)
{
    int err;
    
    err = snd_card_new(NULL, -1, "SimDSP", THIS_MODULE, 0, &sim_dsp_card);
    if (err < 0) return err;
    
    // 1 Wiedergabe-Stream, 0 Aufnahme-Stream
    err = snd_pcm_new(sim_dsp_card, "SimDSP PCM", 0, 1, 0, &sim_dsp_pcm); 
    if (err < 0) goto cleanup_card;
    
    snd_pcm_set_ops(sim_dsp_pcm, SNDRV_PCM_STREAM_PLAYBACK, &sim_dsp_pcm_ops);

    strcpy(sim_dsp_card->driver, "sim_dsp");
    strcpy(sim_dsp_card->shortname, "SimDSP-OSS-Stable");
    sprintf(sim_dsp_card->longname, "Simulated OSS /dev/dsp to ALSA Stable Bridge");
    
    err = snd_card_register(sim_dsp_card);
    if (err < 0) goto cleanup_card;
    
    return 0;

cleanup_card:
    snd_card_free(sim_dsp_card);
    sim_dsp_card = NULL;
    return err;
}


// ----------------------------------------------------------------------
// --- OSS Character Device Implementation ---
// ----------------------------------------------------------------------

// --- OSS open (Korrigiert: Lock ohne Pruefung auf Rueckgabewert) ---
static int sim_dsp_open(struct inode *inode, struct file *file)
{
    struct snd_pcm_substream *substream;
    
    if (!sim_dsp_pcm || !sim_dsp_pcm->streams[SNDRV_PCM_STREAM_PLAYBACK].substream) {
        return -ENODEV;
    }
    
    substream = sim_dsp_pcm->streams[SNDRV_PCM_STREAM_PLAYBACK].substream;
    
    // Lock den Stream (snd_pcm_stream_lock_irq gibt void zurueck)
    snd_pcm_stream_lock_irq(substream);
    
    file->private_data = substream;
    
    printk(KERN_INFO "SIM_DSP: /dev/dsp geoeffnet. ALSA-Stream gebunden.\n");
    return 0;
}

// --- OSS release (Korrigiert: Freigabe) ---
static int sim_dsp_release(struct inode *inode, struct file *file)
{
    struct snd_pcm_substream *substream = file->private_data;

    if (substream) {
        snd_pcm_stream_unlock_irq(substream);
    }
    
    printk(KERN_INFO "SIM_DSP: /dev/dsp geschlossen. ALSA-Stream freigegeben.\n");
    return 0;
}

// --- OSS write (Verwendet stabile ALSA-Funktion) ---
static ssize_t sim_dsp_write(struct file *file, const char __user *buf, size_t count, loff_t *ppos)
{
    struct snd_pcm_substream *substream = file->private_data;
    ssize_t result = 0;

    if (!substream) return -EFAULT;
    
    // Stabile Methode: Kopiert Daten von User-Space in den ALSA-Puffer
    result = snd_pcm_lib_write(substream, buf, count);

    if (result < 0) {
        printk(KERN_ERR "SIM_DSP: Fehler beim Schreiben in den ALSA-Puffer: %zd.\n", result);
        return result;
    }
    
    *ppos += result;
    return result; 
}


// --- OSS ioctl (Korrigiert: 3 Argumente fuer snd_pcm_kernel_ioctl) ---
static long sim_dsp_ioctl(struct file *file, unsigned int cmd, unsigned long arg)
{
    struct snd_pcm_substream *substream = file->private_data;
    struct dsp_runtime *rt;
    int value = (int)arg;
    int err = 0;

    if (!substream || !substream->runtime) return -EFAULT;
    rt = substream->runtime->private_data;

    if (substream->runtime->status->state != SNDRV_PCM_STATE_OPEN) {
         printk(KERN_WARNING "SIM_DSP IOCTL: Parameteränderung nur im offenen Zustand erlaubt.\n");
    }

    switch (cmd) {
        case SOUND_PCM_WRITE_RATE: rt->rate = value; break;
        case SOUND_PCM_WRITE_BITS: if (value != 8 && value != 16) return -EINVAL; rt->bits = value; break;
        case SOUND_PCM_WRITE_CHANNELS: if (value < 1 || value > 2) return -EINVAL; rt->channels = value; break;
        default: return -ENOIOCTLCMD;
    }
    
    // KORREKTUR: snd_pcm_kernel_ioctl benoetigt 3 Argumente in Kernel 6.12
    err = snd_pcm_kernel_ioctl(substream, SNDRV_PCM_IOCTL_RESET, NULL);
    if (err < 0) {
        printk(KERN_ERR "SIM_DSP IOCTL: Fehler bei Reset nach Parameteränderung: %d\n", err);
        return err;
    }

    return value;
}


// --- OSS file_operations ---
static const struct file_operations sim_dsp_fops = {
    .owner          = THIS_MODULE,
    .open           = sim_dsp_open,
    .release        = sim_dsp_release,
    .write          = sim_dsp_write,
    .unlocked_ioctl = sim_dsp_ioctl,
};


// ----------------------------------------------------------------------
// --- Modul Initialisierung und Beendigung ---
// ----------------------------------------------------------------------

static int __init sim_dsp_init(void)
{
    int result;

    if (sim_dsp_new_pcm() < 0) {
        return -EFAULT;
    }

    result = alloc_chrdev_region(&sim_dsp_dev_number, 0, MINOR_COUNT, DEVICE_NAME);
    if (result < 0) {
        snd_card_free(sim_dsp_card);
        printk(KERN_ERR "SIM_DSP: Fehler beim Registrieren der Char Device Region.\n");
        return result;
    }

    cdev_init(&sim_dsp_cdev, &sim_dsp_fops);
    sim_dsp_cdev.owner = THIS_MODULE;
    result = cdev_add(&sim_dsp_cdev, sim_dsp_dev_number, MINOR_COUNT);
    if (result < 0) {
        unregister_chrdev_region(sim_dsp_dev_number, MINOR_COUNT);
        snd_card_free(sim_dsp_card);
        printk(KERN_ERR "SIM_DSP: Fehler beim Hinzufuegen des cdev.\n");
        return result;
    }

    printk(KERN_INFO "SIM_DSP: Modul geladen. Stabile ALSA-Bridge aktiv (Major %d).\n", MAJOR(sim_dsp_dev_number));
    return 0;
}

static void __exit sim_dsp_exit(void)
{
    cdev_del(&sim_dsp_cdev);
    unregister_chrdev_region(sim_dsp_dev_number, MINOR_COUNT);
    
    if (sim_dsp_card) {
        snd_card_free(sim_dsp_card);
    }
    
    printk(KERN_INFO "SIM_DSP: Modul entladen. Stabile ALSA-Bridge beendet.\n");
}

module_init(sim_dsp_init);
module_exit(sim_dsp_exit);
