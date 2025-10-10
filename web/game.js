/* Candy Fall Frenzy - Vanilla Canvas Game */
(function () {
    const canvas = document.getElementById('game');
    const ctx = canvas.getContext('2d');
    
    // Mobile responsive canvas setup
    function resizeCanvas() {
        const container = canvas.parentElement;
        const containerRect = container.getBoundingClientRect();
        const dpr = window.devicePixelRatio || 1;
        
        // Set display size (css pixels)
        canvas.style.width = containerRect.width + 'px';
        canvas.style.height = containerRect.height + 'px';
        
        // Set actual size in memory (scaled up for high-DPI displays)
        canvas.width = containerRect.width * dpr;
        canvas.height = containerRect.height * dpr;
        
        // Scale the drawing context so everything draws at the correct size
        ctx.scale(dpr, dpr);
        
        // Update game dimensions
        game.WIDTH = containerRect.width;
        game.HEIGHT = containerRect.height;
    }

    const ui = {
        score: document.getElementById('score'),
        level: document.getElementById('level'),
        levelGoal: document.getElementById('levelGoal'),
        scoreGoal: document.getElementById('scoreGoal'),
        lives: document.getElementById('lives')
    };

    // Dynamic dimensions - will be updated by resizeCanvas
    let WIDTH = 960;
    let HEIGHT = 720;

    // Grid floor background helpers
    function drawGrid() {
        const horizon = game.HEIGHT * 0.62;
        const spacing = 24;
        ctx.save();
        ctx.strokeStyle = 'rgba(94,203,255,0.45)';
        ctx.lineWidth = 1.2;

        // Horizontal perspective lines
        for (let i = 0; i < 26; i++) {
            const y = horizon + i * i * 0.9 + spacing * 0.25;
            ctx.beginPath();
            ctx.moveTo(game.WIDTH * 0.08, y);
            ctx.lineTo(game.WIDTH * 0.92, y);
            ctx.stroke();
        }

        // Converging vertical lines
        const vanishingX = game.WIDTH / 2;
        const vanishingY = horizon - 120;
        for (let i = 0; i <= 22; i++) {
            const t = i / 22;
            const x = game.WIDTH * 0.08 + t * (game.WIDTH * 0.84);
            ctx.beginPath();
            ctx.moveTo(x, game.HEIGHT);
            ctx.lineTo(vanishingX + (x - vanishingX) * 0.18, vanishingY);
            ctx.stroke();
        }
        ctx.restore();
    }

    function rand(min, max) { return Math.random() * (max - min) + min; }

    const colors = ['#ff4d5a', '#ff46b6', '#ffd84e', '#5ecbff', '#7cff7a'];

    const game = {
        level: 1,
        score: 0,
        lives: 3,
        isRunning: true,
        isPaused: false,
        bucketX: WIDTH / 2,
        bucketWidth: 120,
        bucketHeight: 26,
        candies: [],
        popTexts: [],
        crashTexts: [],
        spawnIntervalMs: 1200,
        fallSpeed: 160,
        lastSpawn: 0,
        WIDTH: WIDTH,
        HEIGHT: HEIGHT
    };

    function updateHUD() {
        ui.level.textContent = String(game.level);
        ui.score.textContent = String(game.score);
        ui.lives.innerHTML = '';
        for (let i = 0; i < game.lives; i++) {
            const heart = document.createElement('div');
            heart.className = 'heart';
            ui.lives.appendChild(heart);
        }
    }

    function calcDifficulty() {
        game.spawnIntervalMs = Math.max(350, 1200 - game.level * 40);
        game.fallSpeed = 120 + game.level * 18; // Reduced base speed and level increment
        game.bucketWidth = Math.max(82, 120 - game.level * 2);
    }

    function spawnCandy() {
        const radius = rand(18, 28);
        const x = rand(radius + 20, WIDTH - radius - 20);
        const hue = colors[Math.floor(rand(0, colors.length))];
        game.candies.push({ x, y: -radius, r: radius, color: hue, vy: rand(0.8, 1.2) });
    }

    function drawCandy(c) {
        ctx.save();
        ctx.shadowColor = c.color;
        ctx.shadowBlur = 18;
        const g = ctx.createRadialGradient(c.x - c.r * 0.3, c.y - c.r * 0.3, c.r * 0.1, c.x, c.y, c.r);
        g.addColorStop(0, 'white');
        g.addColorStop(0.15, c.color);
        g.addColorStop(1, '#1a1a3a');
        ctx.fillStyle = g;
        ctx.beginPath();
        ctx.arc(c.x, c.y, c.r, 0, Math.PI * 2);
        ctx.fill();
        ctx.restore();
    }

    function drawBucket() {
        const y = HEIGHT * 0.76;
        ctx.save();
        ctx.fillStyle = 'rgba(255,216,78,0.9)';
        ctx.strokeStyle = 'rgba(255,216,78,0.9)';
        ctx.lineWidth = 4;
        ctx.shadowColor = '#ffd84e';
        ctx.shadowBlur = 22;
        const w = game.bucketWidth, h = game.bucketHeight;
        ctx.fillRect(game.bucketX - w / 2, y - h / 2, w, h);
        ctx.strokeRect(game.bucketX - w / 2, y - h / 2, w, h);
        ctx.restore();
        return { x: game.bucketX - w / 2, y: y - h / 2, w, h };
    }

    function addPop(x, y) {
        game.popTexts.push({ text: 'POP!', x, y, t: 0 });
    }
    function addCrash(x, y) {
        game.crashTexts.push({ text: 'CRASH!', x, y, t: 0 });
    }

    function drawTextBurst(list, color, life) {
        ctx.save();
        ctx.font = 'bold 52px "Oxanium", sans-serif';
        ctx.textAlign = 'center';
        ctx.textBaseline = 'middle';
        for (let i = list.length - 1; i >= 0; i--) {
            const b = list[i];
            b.t += 1;
            const a = 1 - b.t / life;
            if (a <= 0) { list.splice(i, 1); continue; }
            ctx.globalAlpha = Math.max(0, a);
            ctx.fillStyle = color;
            ctx.shadowColor = color;
            ctx.shadowBlur = 24;
            ctx.fillText(b.text, b.x, b.y - b.t * 1.5);
        }
        ctx.restore();
    }

    const keys = { left: false, right: false };
    
    // Keyboard controls
    window.addEventListener('keydown', (e) => {
        if (e.key === 'a' || e.key === 'A' || e.key === 'ArrowLeft') keys.left = true;
        if (e.key === 'd' || e.key === 'D' || e.key === 'ArrowRight') keys.right = true;
        if (e.key === 'x' || e.key === 'X') game.isRunning = false;
        if (e.key === ' ') {
            e.preventDefault();
            game.isPaused = !game.isPaused;
        }
    });
    window.addEventListener('keyup', (e) => {
        if (e.key === 'a' || e.key === 'A' || e.key === 'ArrowLeft') keys.left = false;
        if (e.key === 'd' || e.key === 'D' || e.key === 'ArrowRight') keys.right = false;
    });
    
    // Mobile touch controls
    const mobileControls = {
        moveLeft: document.getElementById('moveLeft'),
        moveRight: document.getElementById('moveRight'),
        pauseBtn: document.getElementById('pauseBtn'),
        restartBtn: document.getElementById('restartBtn')
    };
    
    // Touch events for movement buttons
    if (mobileControls.moveLeft) {
        mobileControls.moveLeft.addEventListener('touchstart', (e) => {
            e.preventDefault();
            keys.left = true;
        });
        mobileControls.moveLeft.addEventListener('touchend', (e) => {
            e.preventDefault();
            keys.left = false;
        });
        mobileControls.moveLeft.addEventListener('mousedown', (e) => {
            e.preventDefault();
            keys.left = true;
        });
        mobileControls.moveLeft.addEventListener('mouseup', (e) => {
            e.preventDefault();
            keys.left = false;
        });
    }
    
    if (mobileControls.moveRight) {
        mobileControls.moveRight.addEventListener('touchstart', (e) => {
            e.preventDefault();
            keys.right = true;
        });
        mobileControls.moveRight.addEventListener('touchend', (e) => {
            e.preventDefault();
            keys.right = false;
        });
        mobileControls.moveRight.addEventListener('mousedown', (e) => {
            e.preventDefault();
            keys.right = true;
        });
        mobileControls.moveRight.addEventListener('mouseup', (e) => {
            e.preventDefault();
            keys.right = false;
        });
    }
    
    if (mobileControls.pauseBtn) {
        mobileControls.pauseBtn.addEventListener('click', (e) => {
            e.preventDefault();
            game.isPaused = !game.isPaused;
        });
    }
    
    if (mobileControls.restartBtn) {
        mobileControls.restartBtn.addEventListener('click', (e) => {
            e.preventDefault();
            if (!game.isRunning) {
                reset();
            }
        });
    }

    function reset() {
        game.level = 1;
        game.score = 0;
        game.lives = 3;
        game.candies = [];
        game.popTexts = [];
        game.crashTexts = [];
        game.bucketX = game.WIDTH / 2;
        game.isRunning = true;
        game.isPaused = false;
        calcDifficulty();
        updateHUD();
    }

    function update(dt) {
        if (!game.isRunning || game.isPaused) return;
        // bucket movement with improved responsiveness
        const speed = 320; // Reduced speed for smoother control
        const acceleration = 2.5; // Added acceleration for smoother movement
        
        // Apply movement with acceleration for smoother response
        if (keys.left) game.bucketX -= (speed * dt) * acceleration;
        if (keys.right) game.bucketX += (speed * dt) * acceleration;
        game.bucketX = Math.max(80, Math.min(WIDTH - 80, game.bucketX));

        // spawn candies
        game.lastSpawn += dt * 1000;
        if (game.lastSpawn >= game.spawnIntervalMs) {
            game.lastSpawn = 0;
            spawnCandy();
        }

        // move candies
        const bucket = { x: game.bucketX - game.bucketWidth / 2, y: HEIGHT * 0.76 - game.bucketHeight / 2, w: game.bucketWidth, h: game.bucketHeight };
        for (let i = game.candies.length - 1; i >= 0; i--) {
            const c = game.candies[i];
            c.y += game.fallSpeed * c.vy * dt;

            // collision with bucket
            const insideX = c.x + c.r > bucket.x && c.x - c.r < bucket.x + bucket.w;
            const insideY = c.y + c.r > bucket.y && c.y - c.r < bucket.y + bucket.h;
            if (insideX && insideY) {
                addPop(c.x, bucket.y);
                game.candies.splice(i, 1);
                game.score += 1;
                if (game.score % 12 === 0) {
                    game.level += 1;
                    calcDifficulty();
                }
                updateHUD();
                continue;
            }

            // missed
            if (c.y - c.r > HEIGHT) {
                game.candies.splice(i, 1);
                game.lives -= 1;
                addCrash(c.x, HEIGHT * 0.76);
                if (game.lives <= 0) {
                    game.isRunning = false;
                }
                updateHUD();
            }
        }
    }

    function render() {
        // background glow
        const grad = ctx.createLinearGradient(0, 0, WIDTH, HEIGHT);
        grad.addColorStop(0, '#0d0e2b');
        grad.addColorStop(0.5, '#111245');
        grad.addColorStop(1, '#0a0b26');
        ctx.fillStyle = grad;
        ctx.fillRect(0, 0, WIDTH, HEIGHT);

        // radials
        for (let i = 0; i < 2; i++) {
            const g = ctx.createRadialGradient(WIDTH * (i ? 0.82 : 0.18), HEIGHT * 0.32, 0, WIDTH * (i ? 0.82 : 0.18), HEIGHT * 0.32, 360);
            g.addColorStop(0, 'rgba(162,107,255,0.12)');
            g.addColorStop(1, 'rgba(0,0,0,0)');
            ctx.fillStyle = g;
            ctx.beginPath();
            ctx.arc(WIDTH * (i ? 0.82 : 0.18), HEIGHT * 0.32, 420, 0, Math.PI * 2);
            ctx.fill();
        }

        drawGrid();

        // candies
        for (const c of game.candies) drawCandy(c);
        // bucket
        drawBucket();
        // text bursts
        drawTextBurst(game.popTexts, '#7CFF7A', 40);
        drawTextBurst(game.crashTexts, '#ff4d5a', 42);

        if (!game.isRunning) {
            ctx.save();
            ctx.fillStyle = 'rgba(3,6,22,.75)';
            ctx.fillRect(0, 0, WIDTH, HEIGHT);
            ctx.fillStyle = '#ffd84e';
            ctx.font = 'bold 64px "Press Start 2P", monospace';
            ctx.textAlign = 'center';
            ctx.textBaseline = 'middle';
            ctx.shadowColor = '#ffd84e';
            ctx.shadowBlur = 24;
            ctx.fillText('GAME OVER', WIDTH / 2, HEIGHT / 2 - 40);
            ctx.shadowBlur = 0;
            ctx.font = '600 22px "Oxanium", sans-serif';
            ctx.fillStyle = '#bde8ff';
            ctx.fillText('Press R to Restart', WIDTH / 2, HEIGHT / 2 + 28);
            ctx.restore();
        }
    }

    window.addEventListener('keydown', (e) => {
        if ((e.key === 'r' || e.key === 'R') && !game.isRunning) {
            reset();
        }
    });

    let last = performance.now();
    function loop(now) {
        const dt = Math.min(0.033, (now - last) / 1000);
        last = now;
        update(dt);
        render();
        requestAnimationFrame(loop);
    }

    // Initialize
    calcDifficulty();
    updateHUD();
    requestAnimationFrame(loop);
})();


