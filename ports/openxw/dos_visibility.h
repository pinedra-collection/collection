// Included inside the pinned DOS sweep after the mask and span helpers.
// A row with no overlapping faces needs neither a depth ordering stack nor
// per-object visibility lists. Validate first so fallback has no side effects.
static bool simple_row(Visibility *v, const Dos94Sweep *s)
{
    if (s->leftCount || s->rightCount) return false;
    if (!s->sortedCount && !s->activeCount) {
        advance_mask(v,g_flightVpWidth);
        ++dos_sky_rows;
        return true;
    }

    // Merge the two sorted streams with the same tie break as draw_row.
    // Keep the engine ordering for clipped edges, trench cover and overlaps.
    typedef struct { uint16_t event; uint8_t object, face, normal; } Boundary;
    Boundary edges[64];
    unsigned count=s->sortedCount+s->activeCount, normal=0, active=0;
    if (count>sizeof edges/sizeof edges[0]) return false;
    Dos94Raster *r=&Dos94_display->raster;
    unsigned current=0, face=0;
    for (unsigned i=0;i<count;i++) {
        bool next=normal<s->sortedCount && (active==s->activeCount ||
            Dos94Sweep_EventKey(s->sorted[normal].event)<=Dos94Sweep_EventKey(s->active[active].event));
        uint16_t event=next ? s->sorted[normal++].event : s->active[active++].event;
        const Dos94EdgeEvent *e=&r->events[event];
        unsigned id=e->object;
        if (!id || id==128) return false;
        if (id<r->markFirst && current && current!=id) return false;
        if (id<128) {
            const Dos94RasterObject *obj=r->objectById[id];
            if (!obj) return false;
            Dos94RasterEdge edge=obj->edges[e->edge];
            // XOR closes the current face and opens its neighbour. If the
            // old face isn't incident, or two faces open, there is overlap.
            if (face ? (face!=edge.face1 && face!=edge.face2) : (edge.face1 && edge.face2))
                return false;
            face^=edge.face1^edge.face2;
            current=face ? id : 0;
        } else if (id<r->markFirst) {
            current=current ? 0 : id;
        }
        edges[i]=(Boundary){event,current,face,normal};
    }
    if (current) return false;

    // Keep the original VGA endpoints for Gouraud readback and intersect
    // with the cockpit mask. Pinedra draws the hulls at output resolution.
    for (unsigned i=0;i<count;i++) {
        Boundary b=edges[i];
        const Dos94EdgeEvent *e=&r->events[b.event];
        v->eventObject=e->object;
        v->eventX=e->x;
        v->eventLight=e->light;
        v->eventEdge=e->edge;
        v->normalCursor=b.normal;
        v->activeCursor=i+1-b.normal;
        if (!advance_mask(v,e->x)) break;
        // A marking changes material without opening a second object.
        // Use the original swap logic, including its end-of-row cleanup.
        if (e->object>=r->markFirst) {
            marking_event(v,e->edge,(uint8_t)-e->object,e->x);
            continue;
        }
        output_span(v,e->x);
        v->current=b.object;
        if (b.face) {
            v->mesh[b.object].currentFace=b.face;
            v->mesh[b.object].currentLeft=(SpanEndpoint){.x=e->x,.light=e->light};
        }
    }
    v->eventObject=0;
    advance_mask(v,g_flightVpWidth);
    ++dos_simple_rows;
    return true;
}
