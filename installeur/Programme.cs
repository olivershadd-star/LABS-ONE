// SPDX-License-Identifier: AGPL-3.0-or-later
// Installs LABS ONE on Maschine+ from Windows, over the user's own network.
// The password stays in the window: it is never written to a file or shown in
// the log.
using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.Drawing;
using System.Drawing.Drawing2D;
using System.IO;
using System.Linq;
using System.Net;
using System.Net.NetworkInformation;
using System.Net.Sockets;
using System.Reflection;
using System.Text;
using System.Text.RegularExpressions;
using System.Threading;
using System.Threading.Tasks;
using System.Windows.Forms;

namespace LabsOne
{
    static class Programme
    {
        [STAThread]
        static int Main(string[] args)
        {
            AppDomain.CurrentDomain.AssemblyResolve += (o, e) =>
            {
                using (var s = Assembly.GetExecutingAssembly().GetManifestResourceStream(new AssemblyName(e.Name).Name + ".dll"))
                {
                    if (s == null) return null;
                    var b = new byte[s.Length]; int n = 0;
                    while (n < b.Length) n += s.Read(b, n, b.Length - n);
                    return Assembly.Load(b);
                }
            };
            return Ouvrir(args);
        }
        static int Ouvrir(string[] args)
        {
            Application.EnableVisualStyles();
            Application.SetCompatibleTextRenderingDefault(false);
            using (var f = new Fenetre(args)) { Application.Run(f); return f.Resultat; }
        }
    }

    enum Etat { Prete, Bloquee, Muette, Absente }

    static class Reseau
    {
        // Connected is not enough: an antivirus or a VPN may answer instead.
        public static Etat Essayer(string ip)
        {
            using (var s = new Socket(AddressFamily.InterNetwork, SocketType.Stream, ProtocolType.Tcp))
            {
                try
                {
                    var r = s.BeginConnect(new IPEndPoint(IPAddress.Parse(ip), 22), null, null);
                    if (!r.AsyncWaitHandle.WaitOne(5000)) return Etat.Muette;
                    s.EndConnect(r);
                    s.ReceiveTimeout = 5000;
                    var b = new byte[64]; int n = s.Receive(b);
                    return Encoding.ASCII.GetString(b, 0, n).StartsWith("SSH-") ? Etat.Prete : Etat.Muette;
                }
                catch (SocketException e) { return e.SocketErrorCode == SocketError.AccessDenied ? Etat.Bloquee : Etat.Muette; }
            }
        }
        public static List<string> ParNom()
        {
            var r = new List<string>();
            foreach (var nom in new[] { "maschine-plus.local", "maschine-plus" })
            {
                try { r.AddRange(Dns.GetHostAddresses(nom).Where(a => a.AddressFamily == AddressFamily.InterNetwork).Select(a => a.ToString())); }
                catch (SocketException) { }
            }
            return r.Distinct().ToList();
        }
        // Only when the name is unknown: who runs the server of Maschine+ (3019)?
        public static List<string> Voisins()
        {
            var bases = new HashSet<string>(); var exclus = new HashSet<string>(); var r = new List<string>();
            foreach (var c in NetworkInterface.GetAllNetworkInterfaces())
            {
                if (c.OperationalStatus != OperationalStatus.Up || c.NetworkInterfaceType == NetworkInterfaceType.Loopback) continue;
                var p = c.GetIPProperties();
                foreach (var g in p.GatewayAddresses) exclus.Add(g.Address.ToString());
                foreach (var a in p.UnicastAddresses.Select(a => a.Address.ToString()))
                    if (Regex.IsMatch(a, @"^(192\.168\.|10\.\d+\.|172\.(1[6-9]|2\d|3[01])\.)\d+\.\d+$")) { exclus.Add(a); bases.Add(a.Substring(0, a.LastIndexOf('.') + 1)); }
            }
            foreach (var b in bases)
                for (int d = 1; d < 255; d += 32)
                {
                    var lot = Enumerable.Range(d, Math.Min(32, 255 - d)).Select(i => b + i).Where(ip => !exclus.Contains(ip))
                        .Select(ip => { var t = new TcpClient(); return new { ip, t, essai = t.ConnectAsync(ip, 3019) }; }).ToList();
                    try { Task.WaitAll(lot.Select(x => x.essai).ToArray(), 2000); } catch (AggregateException) { }
                    foreach (var x in lot) { if (x.essai.Status == TaskStatus.RanToCompletion) r.Add(x.ip); x.t.Close(); }
                }
            return r;
        }
    }

    class Refus : Exception { public Refus() : base("La Maschine+ refuse ce mot de passe.") { } }

    // Everything that needs SSH.NET, loaded only once the resolver is ready.
    static class Machine
    {
        public static bool Faire(string ip, string mot, bool installer, Action<int, string> avance, Action<string> journal)
        {
            var clavier = new Renci.SshNet.KeyboardInteractiveAuthenticationMethod("root");
            clavier.AuthenticationPrompt += (o, e) => { foreach (var p in e.Prompts) p.Response = mot; };
            var infos = new Renci.SshNet.ConnectionInfo(ip, 22, "root", new Renci.SshNet.PasswordAuthenticationMethod("root", mot), clavier) { Timeout = TimeSpan.FromSeconds(20) };
            using (var c = new Renci.SshNet.SshClient(infos))
            {
                try { c.Connect(); }
                catch (Renci.SshNet.Common.SshAuthenticationException) { throw new Refus(); }
                c.KeepAliveInterval = TimeSpan.FromSeconds(10);
                journal("Connecté à " + ip);
                string texte;
                Commande(c, "if grep -q developer /etc/os-release; then echo /data; else echo /ni; fi", 20, out texte);
                var d = texte.Trim();
                if (d != "/ni" && d != "/data") throw new Exception("Réponse inattendue de la machine : " + d);
                bool ok;
                if (installer)
                {
                    var t = d + "/labs-one-installation";
                    if (!Commande(c, "rm -rf " + t + " && mkdir -p " + t, 30, out texte)) throw new Exception(texte);
                    long taille = Envoyer(c, t + "/p.tar.gz", avance);
                    if (!Commande(c, "[ $(wc -c < " + t + "/p.tar.gz) -eq " + taille + " ]", 20, out texte)) throw new Exception("L'envoi est incomplet. " + texte);
                    journal("Fichiers envoyés (" + taille + " octets)");
                    avance(100, "Installation et lancement...");
                    ok = Commande(c, "cd " + t + " && tar -xzf p.tar.gz && sh labs-one/labs-one.sh installer; r=$?; cd /; rm -rf " + t + "; exit $r", 240, out texte);
                }
                else
                {
                    avance(100, "Lancement...");
                    ok = Commande(c, "sh " + d + "/labs-one/labs-one.sh lancer", 120, out texte);
                }
                foreach (var l in texte.Trim().Split('\n')) journal(l.TrimEnd());
                return ok;
            }
        }
        static bool Commande(Renci.SshNet.SshClient c, string commande, int secondes, out string texte)
        {
            using (var k = c.CreateCommand(commande))
            {
                k.CommandTimeout = TimeSpan.FromSeconds(secondes);
                texte = k.Execute() + k.Error;
                return k.ExitStatus == 0;
            }
        }
        static long Envoyer(Renci.SshNet.SshClient c, string cible, Action<int, string> avance)
        {
            using (var source = Assembly.GetExecutingAssembly().GetManifestResourceStream("labs-one.tar.gz"))
            using (var k = c.CreateCommand("cat > " + cible))
            {
                k.CommandTimeout = TimeSpan.FromSeconds(300);
                var attente = k.BeginExecute();
                using (var tuyau = k.CreateInputStream())
                {
                    var b = new byte[16384]; int n; long fait = 0;
                    while ((n = source.Read(b, 0, b.Length)) > 0)
                    {
                        tuyau.Write(b, 0, n); fait += n;
                        avance((int)(100 * fait / source.Length), "Envoi : " + 100 * fait / source.Length + " %");
                    }
                }
                k.EndExecute(attente);
                return source.Length;
            }
        }
    }

    class Fenetre : Form
    {
        static readonly Color Fond = Color.FromArgb(13, 13, 14), Creux = Color.FromArgb(23, 23, 25), Panneau = Color.FromArgb(27, 27, 30),
            Ligne = Color.FromArgb(71, 71, 76), Encre = Color.FromArgb(242, 241, 239), Gris = Color.FromArgb(169, 168, 166),
            Jaune = Color.FromArgb(250, 214, 44), Sombre = Color.FromArgb(22, 20, 16), Rouge = Color.FromArgb(227, 61, 73), Vert = Color.FromArgb(76, 217, 134);
        readonly Label machine = Texte(24, 116, 432, "Je cherche la Maschine+...", 11), etat = Texte(24, 306, 472, "", 11);
        readonly TextBox mot = new TextBox(), journal = new TextBox();
        readonly Button coller = Bouton("COLLER", 396, 184, 100), installer = Bouton("INSTALLER LABS ONE", 24, 246, 300), lancer = Bouton("RELANCER", 336, 246, 160), copier = Bouton("COPIER LE JOURNAL", 336, 480, 160);
        readonly Panel barre = new Panel();
        readonly string hote, preuves; readonly bool essai;
        string ip; bool occupe; int part; Color temoin = Jaune;
        public int Resultat = 1;

        static Label Texte(int x, int y, int l, string t, float taille)
        {
            return new Label { Left = x, Top = y, Width = l, Height = 40, Text = t, Font = new Font("Segoe UI", taille), ForeColor = Encre, BackColor = Fond, UseMnemonic = false };
        }
        static Button Bouton(string t, int x, int y, int l)
        {
            var b = new Button { Text = t, Left = x, Top = y, Width = l, Height = 34, FlatStyle = FlatStyle.Flat, BackColor = Panneau, ForeColor = Encre, Font = new Font("Segoe UI", 9, FontStyle.Bold) };
            b.FlatAppearance.BorderColor = Ligne;
            return b;
        }
        static string Option(string[] args, string nom)
        {
            int i = Array.IndexOf(args, nom);
            return i >= 0 && i + 1 < args.Length ? args[i + 1] : null;
        }

        public Fenetre(string[] args)
        {
            hote = Option(args, "--hote"); preuves = Option(args, "--essai"); essai = preuves != null;
            Text = "LABS ONE pour Maschine+";
            AutoScaleMode = AutoScaleMode.None; ClientSize = new Size(520, 526); BackColor = Fond;
            FormBorderStyle = FormBorderStyle.FixedSingle; MaximizeBox = false; StartPosition = FormStartPosition.CenterScreen; DoubleBuffered = true;
            mot.SetBounds(24, 186, 360, 30); mot.Font = new Font("Consolas", 14); mot.BackColor = Creux; mot.ForeColor = Encre; mot.BorderStyle = BorderStyle.FixedSingle;
            journal.SetBounds(24, 372, 472, 98); journal.Multiline = true; journal.ReadOnly = true; journal.ScrollBars = ScrollBars.Vertical; journal.BorderStyle = BorderStyle.FixedSingle;
            journal.BackColor = Creux; journal.ForeColor = Gris; journal.Font = new Font("Consolas", 9); journal.TabStop = false;
            barre.SetBounds(24, 352, 472, 8); barre.BackColor = Creux;
            barre.Paint += (o, e) => { using (var b = new SolidBrush(Jaune)) e.Graphics.FillRectangle(b, 0, 0, barre.Width * part / 100, barre.Height); };
            Controls.AddRange(new Control[] { machine, mot, coller, installer, lancer, etat, barre, journal, copier });
            coller.Click += (o, e) => { mot.Text = Copie(); mot.Focus(); };
            mot.TextChanged += (o, e) => Actualiser();
            installer.Click += (o, e) => Partir(true);
            lancer.Click += (o, e) => Partir(false);
            copier.Click += (o, e) => { try { Clipboard.SetText(Text + "\r\n" + journal.Text); copier.Text = "COPIÉ"; } catch (Exception) { } };
            Activated += (o, e) => Prendre();
            Shown += (o, e) => { Prendre(); Chercher(); if (essai) Automatique(); };
            Actualiser();
        }

        static string Copie()
        {
            try { return Clipboard.GetText().Trim(); } catch (Exception) { return ""; }
        }
        // The password of Maschine+ has 16 letters and digits: take it if copied.
        void Prendre()
        {
            var t = Copie();
            if (!occupe && mot.Text == "" && Regex.IsMatch(t, "^[A-Za-z0-9]{16}$")) mot.Text = t;
        }
        void Actualiser()
        {
            bool pret = ip != null && mot.Text.Trim() != "" && !occupe;
            foreach (var b in new[] { installer, lancer }) b.Enabled = pret;
            installer.BackColor = pret ? Jaune : Panneau; installer.ForeColor = pret ? Sombre : Gris;
            mot.ReadOnly = occupe; coller.Enabled = !occupe;
        }
        void Noter(string t)
        {
            BeginInvoke((Action)(() => journal.AppendText((journal.Text == "" ? "" : "\r\n") + DateTime.Now.ToString("HH:mm:ss ") + t)));
        }
        void Dire(Label l, string t, Color c)
        {
            BeginInvoke((Action)(() => { l.Text = t; l.ForeColor = c; if (l == machine) { temoin = c; Invalidate(); } }));
        }

        void Chercher()
        {
            var fil = new Thread(() =>
            {
                string dit = null;
                while (!IsDisposed)
                {
                    try
                    {
                        var ips = hote != null ? new List<string> { hote } : Reseau.ParNom();
                        bool nom = ips.Count > 0;
                        if (!nom) ips = Reseau.Voisins();
                        var e = Etat.Absente;
                        foreach (var a in ips)
                        {
                            e = Reseau.Essayer(a);
                            if (e != Etat.Prete) continue;
                            Noter("Maschine+ trouvée : " + a);
                            BeginInvoke((Action)(() => { ip = a; Actualiser(); }));
                            Dire(machine, "Maschine+ trouvée : " + a, Vert);
                            return;
                        }
                        var t = e == Etat.Bloquee ? "Ton VPN bloque la Maschine+. Coupe-le, je continue."
                            : e == Etat.Muette ? "Elle est là (" + ips[0] + ") mais ne répond pas : rallume-la, SSH sur ON."
                            : "Je ne la vois pas encore. Allume-la, je continue.";
                        if (t != dit) { Dire(machine, t, Jaune); Noter(t); dit = t; }
                        Thread.Sleep(3000);
                    }
                    catch (InvalidOperationException) { return; }
                    catch (Exception x) { Noter("Recherche : " + x.Message); Thread.Sleep(3000); }
                }
            });
            fil.IsBackground = true; fil.Start();
        }

        async void Partir(bool installe)
        {
            if (occupe || ip == null) return;
            occupe = true; part = 0; barre.Invalidate(); Actualiser();
            var m = mot.Text.Trim();
            Dire(etat, "Connexion...", Encre);
            try
            {
                bool ok = await Task.Run(() => Machine.Faire(ip, m, installe,
                    (p, t) => { BeginInvoke((Action)(() => { part = p; barre.Invalidate(); etat.Text = t; })); }, Noter));
                if (ok) { Resultat = 0; Dire(etat, "C'est fait : LABS ONE tourne sur la Maschine+.", Vert); }
                else Dire(etat, "Installé, mais LABS ONE n'a pas démarré. Envoie-moi le journal.", Rouge);
            }
            catch (Refus x) { Noter(x.Message); Dire(etat, x.Message + " Compare-le avec ta photo.", Rouge); }
            catch (SocketException x)
            {
                Noter("Connexion : " + x.Message);
                Dire(etat, x.SocketErrorCode == SocketError.AccessDenied ? "Ton VPN bloque la Maschine+. Coupe-le et recommence." : "La connexion est tombée. Recommence.", Rouge);
            }
            catch (Exception x) { Noter(x.GetType().Name + " : " + x.Message); Dire(etat, "Ça n'a pas abouti. Envoie-moi le journal.", Rouge); }
            occupe = false; Actualiser();
        }

        // For the checks on a real Windows: the same buttons, pressed by the
        // program itself, with a wrong password first.
        async void Automatique()
        {
            for (int i = 0; i < 300 && ip == null; i++) await Task.Delay(100);
            Photo("1-trouvee");
            var bon = mot.Text; Noter("Mot de passe pris tout seul : " + (bon.Length == 16));
            mot.Text = "MauvaisMotDePass"; await Appuyer(installer); Photo("2-refuse"); Noter("Essai refusé : " + etat.Text);
            mot.Text = ""; coller.PerformClick(); await Appuyer(installer); Photo("3-installe");
            int premier = Resultat; Noter("Installation : " + etat.Text);
            Resultat = 1; await Appuyer(lancer); Photo("4-relance");
            if (premier != 0 || bon.Length != 16) Resultat = 1;
            await Task.Delay(300);
            File.WriteAllText(Path.Combine(preuves, "journal.txt"), journal.Text);
            Close();
        }
        async Task Appuyer(Button b)
        {
            b.PerformClick(); await Task.Delay(200);
            while (occupe) await Task.Delay(100);
            await Task.Delay(300);
        }
        void Photo(string nom)
        {
            Refresh();
            using (var i = new Bitmap(Width, Height)) { DrawToBitmap(i, new Rectangle(0, 0, Width, Height)); i.Save(Path.Combine(preuves, nom + ".png")); }
        }

        protected override void OnPaint(PaintEventArgs e)
        {
            var g = e.Graphics; g.SmoothingMode = SmoothingMode.AntiAlias;
            using (var titre = new Font("Segoe UI", 17, FontStyle.Bold)) using (var petit = new Font("Segoe UI", 8, FontStyle.Bold))
            using (var encre = new SolidBrush(Encre)) using (var gris = new SolidBrush(Gris)) using (var rouge = new SolidBrush(Rouge)) using (var trait = new Pen(Ligne)) using (var t = new SolidBrush(temoin))
            {
                // The ANKS mark, as on MODULAR and MORPHOR.
                g.FillPolygon(rouge, new[] { new Point(22, 56), new Point(36, 24), new Point(46, 24), new Point(33, 56) });
                g.FillPolygon(rouge, new[] { new Point(42, 56), new Point(54, 30), new Point(68, 56), new Point(59, 56), new Point(54, 45), new Point(50, 56) });
                g.DrawString("LABS ONE", titre, encre, 76, 16);
                g.DrawString("ANKS LABS   ·   INSTALLATION SUR MASCHINE+", petit, gris, 79, 48);
                g.DrawLine(trait, 24, 78, 496, 78);
                g.DrawString("1   LA MACHINE", petit, gris, 22, 92);
                g.FillEllipse(t, 476, 121, 12, 12);
                g.DrawString("2   LE MOT DE PASSE DE LA MASCHINE+", petit, gris, 22, 162);
                g.DrawString("3   BAISSE LE VOLUME, ENREGISTRE TON PROJET, PUIS :", petit, gris, 22, 224);
            }
        }
    }
}
